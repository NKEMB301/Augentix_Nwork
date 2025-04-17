

/**
 * 
 */

#include <NkUtils/types.h>

#if !defined(NK_EMBEDDED_STDLIB_H_)
# define NK_EMBEDDED_STDLIB_H_
NK_CPP_EXTERN_BEGIN



/**
 * @brief
 *  
 *
 * @return
 * 	
 *
 */
NK_API NK_Size64
NK_ClockNano(void);

/**
 * @brief
 *  
 */
NK_API NK_Size64
NK_ClockMacro(void);

/**
 * @brief
 *  
 */
NK_API NK_Size64
NK_ClockMilli(void);

/**
 * @brief
 *  
 */
NK_API NK_Size64
NK_Clock(void);

 /**
 * @brief
 *  
 *
 * @param path [in]
 *  
 * 
 * @return
 *   NK_True NK_False
 *
 */
NK_API NK_Boolean
NK_HasFile(NK_PChar path);

/**
 * @brief
 *  
 *
 * @details
 *  /usr/bin/sort -> "sort"\n
 *
 */
NK_API NK_PChar
NK_Basename(NK_PChar path);

/**
 * @brief
 *   Epoch, 1970-01-01 00:00:00 +0000 
 */
NK_API NK_UTC1970
NK_UTC(void);




NK_API NK_Void
NK_sleep(NK_Size sec);

NK_API NK_Void
NK_msleep(NK_Size msec);

NK_API NK_Void
NK_usleep(NK_Size usec);

NK_API struct tm *
NK_gmtime(NK_UTC1970 utc, struct tm *TM);


NK_API NK_UTC1970
NK_timegm(struct tm *TM);

NK_API NK_Int
NK_atoi(NK_PChar str);

NK_API NK_Int64
NK_atoi64(NK_PChar str);



/*
* ok return file size , else return 0 when failed
*/
NK_API NK_Int
NK_GetFileSize(NK_PChar path);

NK_API NK_Int
NK_RmFile(NK_PChar path);

NK_Int NK_CreateDir(NK_PChar path);

NK_Int NK_CpDir(NK_PChar path, NK_PChar destPath);

NK_Int NK_ResetDir(NK_PChar path);

NK_Int NK_RmDir(NK_PChar path);

NK_Int NK_ListDir(NK_PChar path, void (*hook)(char *, char *));

NK_Int NK_ReadDir(NK_PChar path, NK_PChar destPath);

NK_Int NK_GetDirFilesCount(NK_PChar path);

NK_Int NK_GetFileLineCount(NK_PChar path,int *iCount);



/*
* @brief need to free after ret_data is set
*  return file size if succee else return -1
*/
NK_Int NK_ReadFile2Buffer(char *filePath, char **ret_data);

NK_Int NK_BackupFile(char *filePath, char *backupFile);

NK_Int NK_SaveBuffer2File(char *filePath, void *data, NK_Int dataSize);

NK_CPP_EXTERN_END
#endif /* NK_EMBEDDED_STDLIB_H_ */






