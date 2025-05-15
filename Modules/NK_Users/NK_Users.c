#include "NK_Export.h"
#include <NkUtils/md5.h>

NK_Int USER_Add(pstUSERPARAM pUser)
{
	NK_Int i = 0, nRet = NK_FALSE;
	stCFG_USERINFO stConfigUser;
	memset(&stConfigUser, 0, sizeof(stConfigUser));

	if( NK_Nil == pUser || !NK_METADATA_ReadUser(&stConfigUser))
	{
		return NK_FALSE;
	}
	do
	{
		if (NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX) <= stConfigUser.nUserCount)
		{
			memset(&stConfigUser, 0, sizeof(stConfigUser));
			NK_ERROR("add user number too max!");
			nRet = NK_FALSE;
			break;
		}
		if (NK_FALSE != stConfigUser.stUser[stConfigUser.nUserCount].bEnable)
		{
			NK_ERROR("BUG: user %d (%s:%s) is still enabled!", stConfigUser.nUserCount, stConfigUser.stUser[stConfigUser.nUserCount].strUserName, stConfigUser.stUser[stConfigUser.nUserCount].strUserpaswd);
			nRet = NK_FALSE;
			break;
		}
		memcpy(&stConfigUser.stUser[stConfigUser.nUserCount], pUser, sizeof(stUSERPARAM));
		stConfigUser.stUser[stConfigUser.nUserCount].bEnable = NK_TRUE;
		stConfigUser.nUserCount++;
		nRet = NK_METADATA_SaveUser(&stConfigUser);
	} while (0);

	memset(&stConfigUser, 0, sizeof(stConfigUser));
	return nRet;
}
NK_Int USER_Del(pstUSERPARAM pUser)
{
	NK_Int i = 0, nRet = NK_FALSE;
	stCFG_USERINFO stConfigUser;
	memset(&stConfigUser, 0, sizeof(stConfigUser));

	if( NK_Nil == pUser || !NK_METADATA_ReadUser(&stConfigUser))
	{
		return NK_FALSE;
	}

	for(i=0;i<stConfigUser.nUserCount;i++)
	{
		if(NK_FALSE == stConfigUser.stUser[i].bEnable)
		{
			continue;
		}
		if(0 == strcasecmp(stConfigUser.stUser[i].strUserName, pUser->strUserName))//
		{
			if (i != stConfigUser.nUserCount - 1)
			{
				memcpy(&stConfigUser.stUser[i], &stConfigUser.stUser[stConfigUser.nUserCount - 1], sizeof(stUSERPARAM));
			}
			memset(&stConfigUser.stUser[stConfigUser.nUserCount - 1], 0 , sizeof(stUSERPARAM));
			stConfigUser.nUserCount--;
			nRet = NK_METADATA_SaveUser(&stConfigUser);
			break;
		}
	}
	memset(&stConfigUser, 0, sizeof(stConfigUser));
	return nRet;
}

NK_Int USER_Modify(pstUSERPARAM pUser)
{
	NK_Int i = 0, nRet = NK_FALSE;
	stCFG_USERINFO stConfigUser;
	memset(&stConfigUser, 0, sizeof(stConfigUser));

	if( NK_Nil == pUser || !NK_METADATA_ReadUser(&stConfigUser))
	{
		return NK_FALSE;
	}

	for(i=0;i<USER_LIST_MAX;i++)
	{
		if(NK_FALSE == stConfigUser.stUser[i].bEnable)
		{
			continue;
		}
//		if(0 == strcasecmp(pUserList->stUser[i].strUserName, pUser->strUserName) &&
//			0 != strcasecmp(pUserList->stUser[i].strUserpaswd, pUser->strUserpaswd))
		if(0 == strcasecmp(stConfigUser.stUser[i].strUserName, pUser->strUserName))
		{
			if(0 == strcasecmp(stConfigUser.stUser[i].strUserpaswd, pUser->strUserpaswd))
			{
				memset(&stConfigUser, 0, sizeof(stConfigUser));
				return NK_TRUE;
			}
			memcpy(&stConfigUser.stUser[i],pUser,sizeof(stUSERPARAM));
			stConfigUser.stUser[i].bEnable = NK_TRUE;
			APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_USER, NK_SOFTPROBE_USER_PASSWD_CHG, "");
			nRet = NK_METADATA_SaveUser(&stConfigUser);
			break;
		}
	}
	memset(&stConfigUser, 0, sizeof(stConfigUser));
	return nRet;
}

NK_Int USER_Check(pstUSERPARAM pUser)
{
	NK_Int i = 0;
	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_USERCFG, &User , sizeof(stCFG_USERINFO)))
	{
		NK_ERROR("NK_CONFIG_GetParam failed for user!");
		return NK_FALSE;
	}
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &ConfigSysCaps , sizeof(stCFG_DEVINFO)))
	{
		NK_ERROR("NK_CONFIG_GetParam failed for devinfo!");
		return NK_FALSE;
	}
	stCFG_SYSMISCINFO stSysmisc;
	memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));

	for(i = 0; i < User.nUserCount; i++)
	{
		if(0 == strcmp(User.stUser[i].strUserName, pUser->strUserName) &&
			0 == strcmp(User.stUser[i].strUserpaswd, pUser->strUserpaswd))
		{
			NK_INFO("check user[%s],passwd[%s] is ok!", pUser->strUserName, pUser->strUserpaswd);
			return NK_TRUE;
		}
	}

	NK_ERROR("User %s is not exist", pUser->strUserName);
	return NK_FALSE;
}

NK_Int NK_USER_Init(NK_PVoid lParam)
{

	NK_TRACE("NK_USER_Init----------ok!\n");
	return NK_TRUE;
}
NK_Int NK_USER_Exit()
{
	NK_TRACE("NK_USER_Exit----------ok!\n");

	return NK_TRUE;
}

NK_Int NK_USER_SetParam(enCFGCMDTYPE enType, pstUSERPARAM pUser)
{
	switch(enType)
	{
		case EN_OPT_CMD_SYS_USER_ADD:////
			{
				if(NK_FALSE == USER_Add(pUser))
				{
					goto ERROR;
				}
			}
			break;
		case EN_OPT_CMD_SYS_USER_DEL:////
			{
				if(NK_FALSE == USER_Del(pUser))
				{
					goto ERROR;
				}
			}
			break;
		case EN_OPT_CMD_SYS_USER_MOD:////
			{
				if(NK_FALSE == USER_Modify(pUser))
				{
					goto ERROR;
				}
			}
			break;
		case EN_OPT_CMD_SYS_USER_CHECK:////
			{
				if(NK_FALSE == USER_Check(pUser))
				{
					APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_USER, NK_SOFTPROBE_USER_AUTH_FAIL, "");
					goto ERROR;
				}
			}
			break;
		default:
			return NK_FALSE;
	}
	NK_TRACE("NK_USER_SetParam----------ok!\n");
	return NK_TRUE;
ERROR:

	NK_TRACE("NK_USER_SetParam----------error!\n");
	return NK_FALSE;
}
NK_Int NK_USER_GetParam(enCFGCMDTYPE enType, pstUSERPARAM pUser)
{
	//EN_SYSCMD_USER_CUR
	NK_Int i = 0;
	stCFG_USERINFO stConfigUser;
	memset(&stConfigUser, 0, sizeof(stConfigUser));

	if( NK_Nil == pUser || !NK_METADATA_ReadUser(&stConfigUser))
	{
		return NK_FALSE;
	}
	for(i=0;i<USER_LIST_MAX;i++)
	{
		if(NK_FALSE == stConfigUser.stUser[i].bEnable)
		{
			continue;
		}
		if(0 == strcmp(pUser->strUserName, stConfigUser.stUser[i].strUserName))
		{
			memcpy(pUser, &stConfigUser.stUser[i],sizeof(stUSERPARAM));
			return NK_TRUE;
		}
	}
	memset(&stConfigUser, 0, sizeof(stConfigUser));
	return NK_FALSE;
}
