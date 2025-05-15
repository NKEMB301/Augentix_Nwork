/*
*	IMPORTANT: READ BEFORE DOWNLOADING, COPYING, INSTALLING OR USING.
*
*	By downloading, copying, installing or using the software you agree to this license.
*	If you do not agree to this license, do not download, install,
*	Copy or use the software.
*
*	Copyright
*
*	Project Name:MediaBuf
*	File Name:
*
*	Writed by
*/


#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef MEDIA_BUF_H_
#define MEDIA_BUF_H_
#ifdef __cplusplus
extern "C" {
#endif

typedef struct MEDIABUF_USER {
	uint32_t forbidden_zero;
}stMEDIABUF_USER, *lpMEDIABUF_USER;

#define NK_MB_FT_PFRAME				0
#define NK_MB_FT_IFRAME				1
#define NK_MB_FT_REFTO_IFRAME		2 /*  */
#define NK_MB_FT_AUDIO				3

extern int MEDIABUF_init();
extern void MEDIABUF_destroy();
/*
 * @brief 
*/
extern void MEDIABUF_free();

extern int MEDIABUF_new(size_t mem_size, const char *preferred_name, const char *alternate_name,
	int entry_available, int key_entry_available, int user_available);
extern void MEDIABUF_del(int id);
extern int MEDIABUF_new_ex(size_t mem_size, const char* preferred_name, const char* alternate_name,
	int entry_available, int key_entry_available, int user_available, void *buf, int bufsize);

typedef void (*fMEDIA_BUF_ON_ENTRY_IN)(const char *name, const void *entry_data, size_t entry_size, bool key_flag);
typedef void (*fMEDIA_BUF_ON_ENTRY_OUT)(const char *name, const void *entry_data, size_t entry_size, bool key_flag);
typedef void (*fMEDIA_BUF_ON_ENTRY_CLEAR)(const char *name, const void *entry_data, size_t entry_size, bool key_flag);
typedef void (*fMEDIA_BUF_ON_USER_CHANGED)(const char *name, bool inc, uint32_t user_number, uint32_t user_max);
typedef void (*fMEDIA_BUF_ON_POOL_EXHAUSTED)(const char *name);

extern void MEDIABUF_hock_entry_in(int id, fMEDIA_BUF_ON_ENTRY_IN on_entry_in);
extern void MEDIABUF_hock_entry_out(int id, fMEDIA_BUF_ON_ENTRY_OUT on_entry_out);
extern void MEDIABUF_hock_entry_clear(int id, fMEDIA_BUF_ON_ENTRY_CLEAR on_entry_clear);
extern void MEDIABUF_hock_user_changed(int id, fMEDIA_BUF_ON_USER_CHANGED on_user_changed);
extern void MEDIABUF_hock_pool_exhausted(int id, fMEDIA_BUF_ON_POOL_EXHAUSTED on_pool_exhausted);

extern lpMEDIABUF_USER MEDIABUF_attach(int id);
extern void MEDIABUF_detach(lpMEDIABUF_USER const user);
extern int MEDIABUF_sync(lpMEDIABUF_USER const user);

#define MEDIA_SYNC2_MAX_TIME		(30)	/* MEDIABUF_SYNC2_LAST_KEY 
											sync2  */

#define MEDIABUF_SYNC_WAIT_NEW_KEY	(0)  /*MEDIABUF_sync */
#define MEDIABUF_SYNC2_BUF_START	(-1) /*mediabuffer*/
#define MEDIABUF_SYNC2_NEWEST_KEY	(-2) /**/
#define MEDIABUF_SYNC2_LAST_KEY		(-3) /**/

extern int MEDIABUF_sync2(lpMEDIABUF_USER const user, int timeSec);
extern int MEDIABUF_set_delay(lpMEDIABUF_USER const user, int delayMs); /**/
/*
 @brief II
*/
extern int MEDIABUF_SyncNewKey(lpMEDIABUF_USER const user);

extern int MEDIABUF_DisableOverwrite(int id);

extern int MEDIABUF_in(int id, const void *data, size_t data_size, uint32_t key_flag, unsigned long long PtsUs);
extern int MEDIABUF_in_request(int id, size_t data_size, uint32_t key_flag, unsigned long long PtsUs);
extern int MEDIABUF_in_append(int id, const void *data_piece, size_t data_piece_size);
extern int MEDIABUF_in_commit(int id);

extern int MEDIABUF_empty(int id);

extern bool MEDIABUF_is_empty(lpMEDIABUF_USER user);
extern int MEDIABUF_out(lpMEDIABUF_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size);
extern int MEDIABUF_out2(lpMEDIABUF_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size);
extern int MEDIABUF_out3(lpMEDIABUF_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size,
	unsigned long long *ptsUs1, unsigned long long *ptsUs2);
extern int MEDIABUF_out4(lpMEDIABUF_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size,
	unsigned long long *ptsUs1, unsigned long long *ptsUs2);
extern int MEDIABUF_out_lock(lpMEDIABUF_USER user);
extern int MEDIABUF_out_try_lock(lpMEDIABUF_USER user);
extern void MEDIABUF_out_unlock(lpMEDIABUF_USER user);

extern int MEDIABUF_lookup_byname(const char *name);
extern uint32_t MEDIABUF_in_speed(int id);
extern uint32_t MEDIABUF_get_BitRate(int id);
extern int MEDIABUF_get_username_by_id(int id, char *name, int len);
extern int MEDIABUF_get_used(int id);

extern void MEDIABUF_dump(int id);
extern int MEDIABUF_GetReadId(lpMEDIABUF_USER user);
/*
 @brief  2mediabuf 2
*/
int MEDIABUF_EnableSameBuf(const char *srcname, const char *dstname, int enableFlag);


/*
 @brief Mediabuffer Delta
 @return -1 deltams
*/
extern int MEDIABUF_GetFrameRxStatistics(int id, int *maxDelta, int *avrageDelta, int *maxLossCounter, int *maxLosTimeMsec);

enum {
	MEDIABUF_CMD_IDLE = 0,
	MEDIABUF_CMD_ENABLE_RX_DELTA_LOG = 1,
	MEDIABUF_CMD_SET_STAT_RANGE_TIME = 2,
	MEDIABUF_CMD_GET_VIDEO_FRAME_CNT = 3,	 /* -1 , >= 0  */
	MEDIABUF_CMD_GET_AUDIO_FRAME_CNT = 4,
	MEDIABUF_CMD_GET_FRAME_CNT = 5,
	
	
	MEDIABUF_CMD_END
};
	
/*
 @brief mediabuffer
*/
extern int MEDIABUF_SetCmd(int id, lpMEDIABUF_USER user, int cmdid, int args, int args2);

extern unsigned int MEDIABUF_GetVideoFrameCount(int id);

#ifdef __cplusplus
};
#endif
#endif //MEDIA_BUF_H_

