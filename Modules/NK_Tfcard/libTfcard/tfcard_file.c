
#include "tfcard_export.h"
#include <dirent.h>

#define PATH_STRING_MAX 256

#define PSTR_FileName__MAX 256
#define NAME_MAX 255 

/////
NK_Void Second2time(NK_Size nlocalSec, struct tm* plocaltime)
{
	localtime_r((time_t *)(&nlocalSec), plocaltime);
}

NK_Int TFFILE_HasFile(NK_PChar path)
{
	NK_Int hasFile = NK_FALSE;
	if(NK_Nil == path || strnlen(path, PATH_STRING_MAX) <= 0)
	{
		return NK_FALSE;
	}
	hasFile = (-1 != access(path, F_OK));
	return (hasFile ? NK_TRUE : NK_FALSE);
}

NK_Size TFFILE_GetLocaltime()
{
	NK_Size utc;
	struct tm setTm;
	utc = time(NULL);
	localtime_r((time_t *)(&utc), &setTm);
	return (setTm.tm_hour * 3600 + setTm.tm_min * 60 + setTm.tm_sec);
}

static inline int REMOVE_FILE(const char *filePath)
{
	if(0 == unlink(filePath)){
		if(0 == remove(filePath)){
			return 0;
		}
	}
	return -1;
}

NK_Int TFFILE_RemoveFile(NK_PChar pFilePath)
{
	if(NK_Nil == pFilePath)
	{
		return NK_FALSE;
	}
	if(0 > access(pFilePath, F_OK))
	{
		//NK_ERROR("access file[%s] err=0x%x \n", pFilePath, errno);
		return NK_FALSE;
	}
	REMOVE_FILE(pFilePath);
	printf("[%s]unlink file %s\n",__func__,pFilePath);
	return NK_TRUE;
}


/**
* ()
* @dir:
*/
static int _s_remove_dir(const char *dir)
{
    char cur_dir[] = ".";
    char up_dir[] = "..";
    char dir_name[128] = {0};
    DIR *dirp = NULL;
    struct dirent *dp = NULL;
    struct stat dir_stat;

    // 
    if ( 0 != access(dir, F_OK) )
    {
        return 0;
    }

    // 
    if ( 0 > stat(dir, &dir_stat) )
    {
        perror("get directory stat error");
        return -1;
    }

    if ( S_ISREG(dir_stat.st_mode) )
    {
	////
	remove(dir);
    }
    else if ( S_ISDIR(dir_stat.st_mode) )
    {
	////
        if(NULL == (dirp = opendir(dir)))
	{
		return -1;
	}
        while((dp=readdir(dirp)) != NULL)
        {
			//  .  ..
			if((0 == strcmp(cur_dir, dp->d_name)) || (0 == strcmp(up_dir, dp->d_name)))
			{
				continue;
			}
			snprintf(dir_name,sizeof(dir_name),"%s/%s", dir, dp->d_name);
			_s_remove_dir(dir_name);   // 
        }
		closedir(dirp);
		rmdir(dir);     // 
    }
    else
    {
        printf("unknow file type!");
    }

    return 0;
}


NK_Int TFFILE_RemoveDir(NK_PChar pDirPath)
{
	if(0 > _s_remove_dir(pDirPath))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int TFFILE_MakeDir(NK_PChar sPathName)
{
	NK_Char DirName[256] = {0};
	NK_Int i, len;
	snprintf(DirName, sizeof(DirName), "%s", sPathName);
	len = strnlen(DirName, sizeof(DirName));
	if('/' != DirName[len-1])
	{
		snprintf(DirName + strnlen(DirName, sizeof(DirName)), sizeof(DirName) - strnlen(DirName, sizeof(DirName)), "/");
	    len++;
	}

	for(i=1; i<len; i++)
	{
	    if('/' == DirName[i])
	    {
	        DirName[i] = '\0';
	        if(access(DirName, F_OK) != 0)
	        {
	            if(mkdir(DirName, 0777) == -1)
	            {
	             //   NK_ERROR("mkdir() failed!");
	                return NK_FALSE;
	            }
	        }
	        DirName[i] = '/';
	     }
	}
	return NK_TRUE;
}

// NK_Int TFFILE_PareFileName(NK_PChar pstrFileName, NK_Size* nSecStart ,NK_Size* nUsedTime, NK_Int* nFileMode,NK_Int* nFileType)
// {
// 	////HHMMSS-00005-T.mp4 
// 	////113425-00060-M.TS 113425-00060-M-0002.TS
// 	NK_Int nSecDay = 0;
// 	NK_PChar pStr = NULL;
// 	NK_PChar pSaveStr = NULL;
// 	NK_Int i = 0;
// 	NK_Char chrMode = 0;
// 	NK_Char strtmp[4] = {0};
// 	if(NK_Nil == pstrFileName)
// 	{
// 		return NK_FALSE;
// 	}
// 	////
// 	if(strnlen("HHMMSS-00005-T-0001.TS", sizeof("HHMMSS-00005-T-0001.TS")) != strnlen(pstrFileName, PSTR_FileName__MAX) && strnlen("HHMMSS-00005-T.TS", sizeof("HHMMSS-00005-T.TS")) != strnlen(pstrFileName, PSTR_FileName__MAX))
// 	{
// 		return NK_FALSE;
// 	}
// 	////
// 	NK_Int bOldFlag = NK_FALSE;
// 	if(strnlen("HHMMSS-00005-T.TS", sizeof("HHMMSS-00005-T.TS")) == strnlen(pstrFileName, PSTR_FileName__MAX))
// 	{
// 		bOldFlag = NK_TRUE;
// 	}

// 	pStr = strtok_r(pstrFileName, "-",&pSaveStr);;
// 	if(!pStr || strnlen("HHMMSS", sizeof("HHMMSS")) != strnlen(pStr, PSTR_FileName__MAX))
// 	{
// 		return NK_FALSE;
// 	}
// 	memset(&strtmp, 0 , sizeof(strtmp));
// 	strtmp[0] = pStr[0];
// 	strtmp[1] = pStr[1];
// 	nSecDay += atoi(strtmp) * 60 * 60;

// 	memset(&strtmp, 0 , sizeof(strtmp));
// 	strtmp[0] = pStr[2];
// 	strtmp[1] = pStr[3];
// 	nSecDay += atoi(strtmp) * 60;

// 	memset(&strtmp, 0 , sizeof(strtmp));
// 	strtmp[0] = pStr[4];
// 	strtmp[1] = pStr[5];
// 	nSecDay += atoi(strtmp);
// 	while((pStr = strtok_r(NULL, "-",&pSaveStr)))
// 	{
// 		i++;
// 		if(1 == i) *nUsedTime = atoi(pStr);
// 		if(2 == i) chrMode = pStr[0]; /////T
// 		if(3 == i && !bOldFlag)
// 		{
// 			snprintf(strtmp,sizeof(strtmp)+1,"%s",pStr);
// 			*nFileType = atoi(strtmp);
// 		}
// 	}
// 	*nFileMode = chrMode;
// 	*nSecStart = nSecDay;

// 	if(bOldFlag)
// 	{
// 		////
// 		*nFileType = TFPLAY_GetFileMode(*nFileMode);
// 	}
// 	return NK_TRUE;
// }

NK_Int TFFILE_PareFileName(NK_PChar pstrFileName, NK_Size* nSecStart, NK_Size* nUsedTime, NK_Int* nFileMode, NK_Int* nFileType)
{
    // HHMMSS-00005-T.mp4 
    // 113425-00060-M.TS 113425-00060-M-0002.TS
    NK_Int nSecDay = 0;
    NK_PChar pStr = NULL;
    NK_PChar pSaveStr = NULL;
    NK_Int i = 0;
    NK_Char chrMode = 0;
    NK_Char strtmp[4] = {0};
    char *endptr = NULL;
    long val = 0;

    // Input validation
    if (pstrFileName == NK_Nil || 
    nSecStart   == NULL   || 
    nUsedTime   == NULL   || 
    nFileMode   == NULL   || 
    nFileType   == NULL)
    {
        return NK_FALSE;
    }

    // Initialize output parameters
    *nSecStart = 0;
    *nUsedTime = 0;
    *nFileMode = 0;
    *nFileType = 0;

    // Validate filename length
    size_t len = strnlen(pstrFileName, PSTR_FileName__MAX);
    if (len != strnlen("HHMMSS-00005-T-0001.TS", sizeof("HHMMSS-00005-T-0001.TS")) && 
        len != strnlen("HHMMSS-00005-T.TS", sizeof("HHMMSS-00005-T.TS")))
    {
        return NK_FALSE;
    }

    NK_Int bOldFlag = (len == strnlen("HHMMSS-00005-T.TS", sizeof("HHMMSS-00005-T.TS")));

    // Make a copy of the input string since strtok_r modifies it
    NK_Char filenameCopy[PSTR_FileName__MAX];
    strncpy(filenameCopy, pstrFileName, sizeof(filenameCopy) - 1);
    filenameCopy[sizeof(filenameCopy) - 1] = '\0';

    pStr = strtok_r(filenameCopy, "-", &pSaveStr);
    if (!pStr || strnlen(pStr, PSTR_FileName__MAX) != 6) // HHMMSS should be 6 chars
    {
        return NK_FALSE;
    }

    // Parse hours (first 2 chars)
    strtmp[0] = pStr[0];
    strtmp[1] = pStr[1];
    strtmp[2] = '\0';
    val = strtol(strtmp, &endptr, 10);
    if (endptr == strtmp || *endptr != '\0' || val < 0 || val > 23)
    {
        return NK_FALSE;
    }
    nSecDay += val * 60 * 60;

    // Parse minutes (next 2 chars)
    strtmp[0] = pStr[2];
    strtmp[1] = pStr[3];
    strtmp[2] = '\0';
    val = strtol(strtmp, &endptr, 10);
    if (endptr == strtmp || *endptr != '\0' || val < 0 || val > 59)
    {
        return NK_FALSE;
    }
    nSecDay += val * 60;

    // Parse seconds (last 2 chars)
    strtmp[0] = pStr[4];
    strtmp[1] = pStr[5];
    strtmp[2] = '\0';
    val = strtol(strtmp, &endptr, 10);
    if (endptr == strtmp || *endptr != '\0' || val < 0 || val > 59)
    {
        return NK_FALSE;
    }
    nSecDay += val;

    // Parse remaining parts
    while ((pStr = strtok_r(NULL, "-", &pSaveStr)))
    {
        i++;
        if (1 == i) 
        {
            // Parse used time
            val = strtol(pStr, &endptr, 10);
            if (endptr == pStr || *endptr != '\0' || val < 0)
            {
                return NK_FALSE;
            }
            *nUsedTime = (NK_Size)val;
        }
        else if (2 == i) 
        {
            chrMode = pStr[0]; // T/M/etc.
        }
        else if (3 == i && !bOldFlag) 
        {
            // Parse file type number
            val = strtol(pStr, &endptr, 10);
            if (endptr == pStr || *endptr != '\0' || val < 0)
            {
                return NK_FALSE;
            }
            *nFileType = (NK_Int)val;
        }
    }

    *nFileMode = chrMode;
    *nSecStart = nSecDay;

    if (bOldFlag)
    {
        *nFileType = TFPLAY_GetFileMode(*nFileMode);
    }

    return NK_TRUE;
}
//--anary--
#if defined(SUPPORT_INDIA_PROJECT)

static int convertToSeconds(const char *timeStr)
{
    if (!timeStr) return -1; // null check

    // Ensure the string has at least 6 digits (HHMMSS format)
    for (int i = 0; i < 6; i++) {
        if (timeStr[i] == '\0' || !isdigit((unsigned char)timeStr[i])) {
            return -1; // invalid input
        }
    }

    int hour   = (timeStr[0] - '0') * 10 + (timeStr[1] - '0');
    int minute = (timeStr[2] - '0') * 10 + (timeStr[3] - '0');
    int second = (timeStr[4] - '0') * 10 + (timeStr[5] - '0');

    // Optional: validate ranges
    if (hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 ||
        second < 0 || second > 59) {
        return -1; // invalid time
    }

    return hour * 3600 + minute * 60 + second;
}
// 
// static int convertToSeconds(const char *timeStr)
// {
// 	int hour, minute, second;
// 	(timeStr, "%2d%2d%2d", &hour, &minute, &second);
// 	return hour * 3600 + minute * 60 + second;
// }

//--anary--
static NK_Int TFFILE_PareFileName2(NK_PChar pstrFileName,
                                   NK_Size* nSecStart,
                                   NK_Size* nUsedTime,
                                   NK_Int* nFileMode,
                                   NK_Int* nFileType)
{
    //// Example formats:
    //// 130443-00017-T-0001.TS  
    //// CP4GJ00001_151259_151521.mp

    if (pstrFileName == NK_Nil) {
        return NK_FALSE;
    }

    if (strnlen(pstrFileName, PSTR_FileName__MAX) < 6) {
        return NK_FALSE;
    }

    char *saveptr = NK_Nil;
    char *token   = NK_Nil;
    char *startTimeStr = NK_Nil;
    char *endTimeStr   = NK_Nil;
    int nSecEnd;

    // First token (userKey or prefix before '_')
    token = strtok_r(pstrFileName, "_", &saveptr);
    if (NK_Nil == token) {
        return NK_FALSE;
    }

    // Second token = start time string (HHMMSS expected)
    token = strtok_r(NK_Nil, "_", &saveptr);
    if (NK_Nil == token) {
        return NK_FALSE;
    }

    // Validate length (must be exactly 6 digits)
    size_t len = strnlen(token, 16);
    if (len != 6) {
        return NK_FALSE;
    }
    for (size_t i = 0; i < 6; i++) {
        if (!isdigit((unsigned char)token[i])) {
            return NK_FALSE;
        }
    }
    startTimeStr = token;

    // Third token = end time string
    token = strtok_r(NK_Nil, "_", &saveptr);
    if (NK_Nil == token) {
        return NK_FALSE;
    }
    len = strnlen(token, 16);
    if (len != 6) {
        return NK_FALSE;
    }
    for (size_t i = 0; i < 6; i++) {
        if (!isdigit((unsigned char)token[i])) {
            return NK_FALSE;
        }
    }
    endTimeStr = token;

    // Convert safely using the new convertToSeconds
    *nSecStart = convertToSeconds(startTimeStr);
    nSecEnd    = convertToSeconds(endTimeStr);

    // Ensure result is valid
    if (*nSecStart < 0 || nSecEnd < 0) {
        return NK_FALSE;
    }

    *nUsedTime = nSecEnd - *nSecStart;
    if (*nUsedTime < 0) {
        return NK_FALSE; // sanity check
    }

    *nFileType = 1;  // Example: set file type (custom logic?)
    if (nFileMode) {
        *nFileMode = 0; // Default mode unless you parse it later
    }

    return NK_TRUE;
}


// NK_Int TFFILE_PareFileName2(NK_PChar pstrFileName, NK_Size* nSecStart ,NK_Size* nUsedTime, NK_Int* nFileMode,NK_Int* nFileType)
// {
// 	////130443-00017-T-0001.TS  CP4GJ00001_151259_151521.mp
// 	if(NK_Nil == pstrFileName)
// 	{
// 		return NK_FALSE;
// 	}
// 	if (strnlen(pstrFileName, PSTR_FileName__MAX) < 6)
// 	{
// 		return NK_FALSE;
// 	}
// 	int startTime, endTime;
// 	if ((pstrFileName, "%*[^_]_%d_%d", &startTime, &endTime) != 2)
// 	{
// 		return NK_FALSE;
// 	}

// 	char *saveptr; // strtok_r
// 	char *token; // 
// 	char *startTimeStr, *endTimeStr; // 
// 	int nSecEnd; // 

// 	token = strtok_r(pstrFileName, "_", &saveptr); //userKey
// 	if(NK_Nil == token)
// 	{
// 		return NK_FALSE;
// 	}

// 	token = strtok_r(NULL, "_", &saveptr); // 
// 	if(NK_Nil == token || strnlen("HHMMSS", sizeof("HHMMSS")) != strnlen(token, NAME_MAX))
// 	{
// 		return NK_FALSE;
// 	}
// 	startTimeStr = token;

// 	// 
// 	token = strtok_r(NULL, "_", &saveptr);
// 	if(NK_Nil == token)
// 	{
// 		return NK_FALSE;
// 	}
// 	endTimeStr = token;

// 	// 
// 	*nSecStart = convertToSeconds(startTimeStr);
// 	nSecEnd = convertToSeconds(endTimeStr);

// 	// 
// 	*nUsedTime = nSecEnd - *nSecStart;

// 	//
// 	*nFileType = 1;

// 	return NK_TRUE;
// }
#endif

////
NK_Int  TFFILE_GetOldDir(NK_PChar pFilePath, NK_PChar pOldDirPath, NK_Int PathLen, NK_PChar pOldDirName, NK_Int NameLen)
{
	struct dirent **entry_list;
	NK_Int count;
	struct stat buf;
	NK_Int result = 0;
	NK_Int i = 0, j = 0;
	NK_Int nRmNumber = 0;

	NK_Char strRmFile[128] = {0};
	NK_Char strCmpPath[128] = {0};
	if(NK_Nil == pFilePath)
	{
		return NK_FALSE;
	}

	count = scandir(pFilePath, &entry_list, 0, alphasort);
	if (count < 0)
	{
		return NK_FALSE;
	}

    if((count == 2 && (0 == strcmp(entry_list[0]->d_name,".")) && (0 == strcmp(entry_list[1]->d_name,".."))) || count == 0)
    {
        if(NK_Nil != entry_list)
        {
            for(i = 0; i < count; i++)
            {
                free(entry_list[i]);
            }
            free(entry_list);
        }
        return NK_FALSE;
    }

	for (i = 0; i < count; i++)
	{
        struct dirent *entry;
        entry = entry_list[i];

		memset(strRmFile, 0 , sizeof(strRmFile));
		snprintf(strRmFile,sizeof(strRmFile),"%s/%s",pFilePath,entry->d_name);
		memset(&buf, 0 , sizeof(struct stat));
		if(0 != (result = stat(strRmFile,&buf)))
		{
       		free(entry);
			continue;
		}
		if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
		{
			free(entry);
			continue;
		}
		if(S_ISDIR(buf.st_mode)) ////
		{
			snprintf(pOldDirPath, PathLen, "%s",strRmFile);
			snprintf(pOldDirName, NameLen, "%s", entry->d_name);
            for(j = i; j < count; j++)
            {
                free(entry_list[j]);
            }
			break;
		}
       free(entry);
    }
    free(entry_list);

    //
    count = scandir(pOldDirPath, &entry_list, 0, alphasort);
    if(count < 0)
    {
       return NK_TRUE;
    }

    if((count == 2 && (0 == strcmp(entry_list[0]->d_name,".")) && (0 == strcmp(entry_list[1]->d_name,".."))) || count == 0)
    {
        if(NK_Nil != entry_list)
        {
            for(i = 0; i < count; i++)
            {
                free(entry_list[i]);
            }
            free(entry_list);
        }
        return NK_TRUE;
    }

    for (i = 0; i < count; i++)
    {
        struct dirent *entry;
        entry = entry_list[i];

        memset(strRmFile, 0 , sizeof(strRmFile));
        snprintf(strRmFile, sizeof(strRmFile), "%s/%s",pOldDirPath,entry->d_name);
        memset(&buf, 0 , sizeof(struct stat));
        if(0 != (result = stat(strRmFile,&buf)))
        {
            free(entry);
            continue;
        }
        if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
        {
            free(entry);
            continue;
        }
        if(S_ISDIR(buf.st_mode)) ////
        {
            printf("get old hour:%s\n", strRmFile);
            snprintf(pOldDirPath, PathLen, "%s",strRmFile);
            snprintf(pOldDirName, NameLen, "%s/%s", strCmpPath, entry->d_name);
            for(j = i; j < count; j++)
            {
                free(entry_list[j]);
            }
            break;
        }
        free(entry);
    }
    free(entry_list);
	return NK_TRUE;
}


NK_Int  TFFILE_RemoveOldfile(NK_PChar pFilePath, NK_Int nTotal)
{
	struct dirent **entry_list;
	NK_Int count;
	struct stat buf;
	NK_Int result = 0;
	NK_Int i = 0, j = 0;
	NK_Int nRmNumber = 0;

	NK_Char strRmFile[128] = {0};
	if(NK_Nil == pFilePath)
	{
		return NK_FALSE;
	}

	count = scandir(pFilePath, &entry_list, 0, alphasort);
	if (count < 0)
	{
//		NK_ERROR("scandir err[%d] ERR!\n", count);
		return NK_FALSE;
	}
	else if(count > 1000)
	{
		////1000
		////1024
		NK_ERROR("Directory file exception(count > 1024), forced to delete directory(count:%d To 0)\n",count);
		count = 0;
	}
	else if(count == 1 && strnlen(entry_list[i]->d_name, NAME_MAX + 1)	== 0)
	{
		//count1 name  0 
		count = 0;
		NK_ERROR("Directory file exception(count = 1 name_len = 0) forced to delete directory");
	}
    if((count == 2 && (0 == strcmp(entry_list[0]->d_name,".")) && (0 == strcmp(entry_list[1]->d_name,".."))) || count == 0)
    {
        if(NK_Nil != entry_list)
        {
            for(i = 0; i < count; i++)
            {
                free(entry_list[i]);
            }
            free(entry_list);
        }

        if(rmdir(pFilePath) < 0)
        {
            return NK_FALSE;
        }
        return NK_TRUE;
    }

	for (i = 0; i < count; i++)
	{
        struct dirent *entry;
        entry = entry_list[i];

		memset(strRmFile, 0 , sizeof(strRmFile));
		snprintf(strRmFile, sizeof(strRmFile), "%s/%s",pFilePath,entry->d_name);
		memset(&buf, 0 , sizeof(struct stat));
		if(0 != (result = stat(strRmFile,&buf)))
		{
			if(count -1 == i)
			{
				if(rmdir(pFilePath) < 0)
				{
					free(entry);
					free(entry_list);
					return NK_FALSE;
				}
			}
			free(entry);
			continue;
		}
		if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
		{
       		free(entry);
			continue;
		}
		if(S_ISREG(buf.st_mode)) ////
		{
			if(nRmNumber < nTotal)
			{

				TFFILE_RemoveFile(strRmFile); ////
			}
			else
			{
                for(j = i; j < count; j++)
                {
                    free(entry_list[j]);
                }
				break;
			}

			nRmNumber ++;
//			NK_INFO(" rm %s is file \n", strRmFile);
		}
		if(S_ISDIR(buf.st_mode)) ////
		{
//			NK_INFO("%s is dir \n", strRmFile);
		}
       free(entry);
    }
    free(entry_list);
    sync();
	return NK_TRUE;
}





