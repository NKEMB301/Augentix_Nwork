#ifndef __NK_MEDIABUFFER__
#define __NK_MEDIABUFFER__

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include <inttypes.h>

#include "media_pool.h"
#include "media_buf.h"


#define NK_MB_SUCCESS 0          //
#define NK_MB_INVALID_HANDLE -1  //
#define NK_MB_NO_BUFFER -2       //
#define NK_MB_TOO_SMALL -3       //
#define NK_MB_INVALID_INDEX -4   //
#define NK_MB_NO_DATA	-5
#define NK_MB_BUSY		-6
#define NK_MB_RETRY		-7

#define NK_MB_NULL	(0)



#ifdef __cplusplus
extern "C" {
#endif

typedef struct MB_USER
{
	unsigned long pool;
	int userId;
	int rdPos;
}stMB_USER, *lpMB_USER;


unsigned long NK_MEDIABUFFER_init(const char *name,  int size, int max_user, void *buf, int bufsize) ;
void NK_MEDIABUFFER_deinit(unsigned long pHandle);

char *NK_MEDIABUFFER_name(unsigned long pHandle);

lpMB_USER NK_MEDIABUFFER_user_attach(unsigned long pHandle);
void NK_MEDIABUFFER_user_detach(lpMB_USER user);
int NK_MEDIABUFFER_user_sync(lpMB_USER user);
int NK_MEDIABUFFER_user_sync2(lpMB_USER user, int timeSec);
/*
 @brief II
*/
int NK_MEDIABUFFER_User_SyncNewKey(lpMB_USER user);

/**
 @brief I
*/
int NK_MEDIABUFFER_User_SetDelay(lpMB_USER user, int delayMs);



int NK_MEDIABUFFER_in(unsigned long const pool, const void *data, size_t data_size, size_t key_flag, bool wait_block, unsigned long long PtsUs);
int NK_MEDIABUFFER_in_request(unsigned long const pHandle, size_t data_size, size_t key_flag, bool wait_block, unsigned long long PtsUs);
int NK_MEDIABUFFER_in_append(unsigned long const pHandle, const void *data_piece, size_t data_piece_size);
int NK_MEDIABUFFER_in_commit(unsigned long const pHandle);


int NK_MEDIABUFFER_out_lock(lpMB_USER user, int block);
void NK_MEDIABUFFER_out_unlock(lpMB_USER user);
int NK_MEDIABUFFER_out(lpMB_USER user, void **ret_data_ptr, void* ret_data, size_t *ret_size, unsigned long long *PtsUs1, unsigned long long *PtsUs2);
int NK_MEDIABUFFER_out_ex(lpMB_USER user, void **ret_data_ptr, void* ret_data, size_t *ret_size, unsigned long long *PtsUs1, unsigned long long *PtsUs2, bool need_I_frame);

void NK_MEDIABUFFER_hock_entry_in(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_IN on_entry_in);
void NK_MEDIABUFFER_hock_entry_out(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_OUT on_entry_out);
void NK_MEDIABUFFER_hock_entry_clear(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_CLEAR on_entry_clear);
void NK_MEDIABUFFER_hock_user_changed(unsigned long const pHandle, fMEDIA_POOL_ON_USER_CHANGED on_user_changed);
void NK_MEDIABUFFER_hock_pool_exhausted(unsigned long const pHandle, fMEDIA_POOL_ON_POOL_EXHAUSTED on_pool_exhausted);

bool NK_MEDIABUFFER_is_empty(lpMB_USER user);
int NK_MEDIABUFFER_clear(unsigned long pHandle); /* must call in write thread/user*/


unsigned int NK_MEDIABUFFER_getWriteCount(unsigned long pHandle);
int NK_MEDIABUFFER_getCurrentFPS(unsigned long pHandle);
int NK_MEDIABUFFER_getCurrentBitrate(unsigned long pHandle);
int NK_MEDIABUFFER_getUserReadCount(unsigned long pHandle);

void NK_MEDIABUFFER_Free(unsigned long pHandle);


void NK_MEDIABUFFER_dump(unsigned long pHandle);
int NK_MEDIABUFFER_GetReadId(lpMB_USER user);

int NK_MEDIABUFFER_DisableOverwrite(unsigned long pHandle);

/*
 @brief Mediabuffer Delta
 @return -1 deltams
*/
int NK_MEDIABUFFER_GetFrameRxStatistics(unsigned long pHandle, int *maxDelta, int *avrageDelta, int *maxLossCounter, int *maxLosTimeMsec);

int NK_MEDIABUFFER_SetCmd(lpMB_USER user, unsigned long pHandle, int cmdid, int args1, int args2);

unsigned int NK_MEDIABUFFER_getVideoFrameCount(unsigned long pHandle);

#ifdef __cplusplus
}
#endif

#endif
