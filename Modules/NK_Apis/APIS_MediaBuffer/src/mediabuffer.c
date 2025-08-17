#include "mediabuffer.h"
#include "mediabuf_debug.h"
#include "rwlock.h"
#include <sys/prctl.h>

#ifdef __ANDROID__
#include <sys/atomics.h>
#include <android/log.h>
#define MB_INFO(...) {__android_log_print(ANDROID_LOG_INFO, "videoconnect", __VA_ARGS__);}
#define AtomicInc(a)  __atomic_inc(a);
#define AtomicDec(a)  __atomic_dec(a);
#define AtomicSwap(a,b,c) __atomic_swap(a,b);
#endif

#ifdef __APPLE__
#include <libkern/OSAtomic.h>
#define MB_INFO(...) {fprintf(stderr, __VA_ARGS__);}
#define AtomicInc(a)  OSAtomicIncrement32(a);
#define AtomicDec(a)  OSAtomicDecrement32(a);
#define AtomicSwap(a,b,c) OSAtomicCompareAndSwap32(c,a,b);
#include <unistd.h>
#include "osxtime.h"
#endif

#ifdef WIN32
#include <windows.h>
#define MB_INFO(...) {fprintf(stderr, __VA_ARGS__);}
#define AtomicInc(a)  InterlockedIncrement(a);
#define AtomicDec(a)  InterlockedDecrement(a);
#define AtomicSwap(a,b,c) InterlockedExchange(b,a);
#include <unistd.h>
#include "wintime.h"
#endif

#ifdef __linux__
#define MB_INFO(...) {fprintf(stderr, __VA_ARGS__);}
#define AtomicInc(a)  __sync_add_and_fetch (a, 1);
#define AtomicDec(a)  __sync_sub_and_fetch (a, 1);
#define AtomicSwap(a,b,c) __sync_val_compare_and_swap(b,c,a);
#include <unistd.h>
#include <time.h>
#endif

#ifdef KERNEL_RTOS
#define MB_INFO(...) {fprintf(stderr, __VA_ARGS__);}
#define AtomicInc(a)  __sync_add_and_fetch_4 (a, 1);
#define AtomicDec(a)  __sync_sub_and_fetch_4 (a, 1);
#define AtomicSwap(a,b,c) __sync_bool_compare_and_swap_4(b,c,a);
#include <unistd.h>
#include <time.h>
#endif


#ifdef __cplusplus
extern "C" {
#endif

#define _MAX_MB_USER	(16)

#define _MAX_KEY		(10)

#define _MIN_KEEP_FRAME	(3)

#define MAX_DELTA_KEEP_TIME_MS		(30*1000)
#define DEFAULT_DELTA_TIME_MS		(200)
#define MAX_VALID_DELTA_TIME_MS		(4*1000) /*  */
#define THREAD_NAME_lEN				(32)

#define TEMP_MAX_LEN 256

#define MB_THREAD_WAITAWHILE()	usleep(1)

typedef unsigned int uint32_t;
//typedef unsigned long long uint64_t;

typedef struct _bufhdr {
    unsigned int _flag;
	unsigned int _id;
	unsigned int _vid; /*  */
    unsigned int _buftype;
    unsigned int _buflen;
    unsigned int _prevpos;
    unsigned int _nextpos;
    uint64_t _timestamp;
} _BUFHDR, *PBUFHDR;


#define MEDIABUF_MAGIC1	(0xEAFB7AA7)
#define MEDIABUF_MAGIC2	(0xAEBF7BB7)
typedef struct _mediabuffer {
	char _name[32];
	unsigned int magic1;
    unsigned int _readpos[_MAX_MB_USER];
    unsigned int _readposNext[_MAX_MB_USER];
    unsigned int _readposId[_MAX_MB_USER];
    unsigned int _readposVid[_MAX_MB_USER];	 /* ID */
    unsigned int _readposAid[_MAX_MB_USER];	 /* ID */
    unsigned int _readLastKeyId[_MAX_MB_USER]; /* IID _keyId
    	VIVIkeyGOP */
	unsigned int _readRemindCnt[_MAX_MB_USER]; /*  */

    unsigned int _writepos_start;   /* mediabuffer reset*/
    unsigned int _writepos;
	unsigned int _writeBigId;
	unsigned int _writeposId;
	unsigned int _writeposVid;
    unsigned int _lastwritepos;

	unsigned int magic2;
    volatile int _readlock[_MAX_MB_USER];
    volatile int _writelock;
	volatile int _destroyLock; /* */

	unsigned int _readT1[_MAX_MB_USER];
    unsigned char *_buf;
    unsigned int _bufsize;
	unsigned char *_pKeyBuf;
	unsigned int _keyBufSize;
	unsigned int _keyCount;  /* I*/
	unsigned int _curKeyNum; /* I */
	unsigned int _keyPos[2]; /* 0 */
	unsigned int _keySize[2];
	unsigned int _keyId[2];
	unsigned int _MinorKeyPos[2]; /* I */
	unsigned long long _keyPtsUs[2];
	unsigned long long _keySysPtsSec[2]; /*IPC*/
    int _overwriteread[_MAX_MB_USER];
    int _isuse[_MAX_MB_USER];
    int _delayMs[_MAX_MB_USER]; /**/


	int bOverwriteEnable; /**/
	int bWriteStop;
	int _writing; //write  mode:  start, append, ... stop
	unsigned int _writeposTmp;
	unsigned int _writeposTmp2;
	_BUFHDR _wrBufHdr;
	unsigned int _writingPos;
	unsigned long long _writingPts;

	int _max_users;
	stMB_USER** _users;
	lpRW_LOCK _usr_op_lock; /*  */

	lpRW_LOCK _lock; /**/
	int _readlock2[_MAX_MB_USER]; /*  _lockread lock*/
	int _writelock2; /*  _lock writte lock*/
	int _readlockBlockFlag[_MAX_MB_USER]; /* blockunblocking */

	/* debug info */
    unsigned int _readcount[_MAX_MB_USER];
    unsigned int _readVcount[_MAX_MB_USER]; /**/

    int _fps;
    int _bitrate;
    unsigned long long _lasttime; /* */
    unsigned long long _lasttime2; /*Mediabuffer */
    unsigned long long _lasttime2V; /*_lasttime2video */
	unsigned long long maxRxDelta; /*  */
	unsigned long long maxRxDelta2; /*  */
	unsigned long long maxRxDelta2Tmp; /*  */
	unsigned long long maxRxUpdTime; /*  */
	unsigned long long uAverageRxUpdTime; /*  */
	int uAverageRxDeltaTmp;   				 /*  */
	int uAverageRxDelta;   				 /*  */
	int uRxCounter;    					/*  */
	unsigned long long uLastVFramePts; /*  */
	int uLossFrameCounterTmp; /* PTS>1 */
	int uLossFrameCounter; /* PTS>1 */
	unsigned long long uLossPtsCounterTmp; /*  */
	unsigned long long uLossPtsCounter; /*  */

	int bFrameTimeLogEn;
	int uDeltaStatRangeTime;

    int _lastwritecount;
    int _bitwritecount;
	unsigned int _currentReadId[_MAX_MB_USER];

	/* pre-Record Time*/
	int preRecordSec[_MAX_MB_USER];
	unsigned long long _lastReadPts[_MAX_MB_USER];
	int EnablePreReocrd;

	/* sync */
	int syncType[_MAX_MB_USER]; /**/
	int syncIntervalSec[_MAX_MB_USER]; /*  */

	// hook
	fMEDIA_POOL_ON_ENTRY_IN on_entry_in;
	fMEDIA_POOL_ON_ENTRY_OUT on_entry_out;
	fMEDIA_POOL_ON_ENTRY_CLEAR on_entry_clear;
	fMEDIA_POOL_ON_USER_CHANGED on_user_changed;
	fMEDIA_POOL_ON_POOL_EXHAUSTED on_pool_exhausted;

	int bUseExter;
} _MEDIA_BUFFER, *PMEDIA_BUFFER;


#define _MB_ENTRY_MAGIC		(0xffefface)

#define _MAX_MB_NAME	(16)

//#define WRITE_WRITE_LOG
#ifdef WRITE_WRITE_LOG
static FILE *_pf_writelog = NULL;
static FILE *_pf_writelog2 = NULL;

static void* file_new(const char *name)
{
	FILE *f=fopen(name,"wb+");
	if(f==NULL){
		printf("open file failed\n");
		return NULL;
	}
	printf("create file:%s success\n",name);
	return (void *)f;
}

static int file_write(FILE *f,char *buf)
{
	if(fwrite(buf,strnlen(buf, TEMP_MAX_LEN),1,f)!=1){
		printf("write file failed\n");
		return -1;
	}
	return 0;
}
static int file_writeLine(FILE *f,char *buf)
{
	if(fputs(buf, f)<0){
		printf("write file failed\n");
		return -1;
	}
	return 0;
}

static int file_sync(FILE *f)
{
	if (f) {
		int fd = fileno(f);
		if (fd > 0) {
			fsync(fd);
		}
	}
 	return 0;
}

static void file_close(FILE *f)
{
	if (f) {
		fclose(f);
	}
}


#endif

static unsigned long long clock_ms()
{
    unsigned long long ts = 0;
    struct timespec sys_clk;
//	clock_gettime(CLOCK_MONOTONIC, (struct timeval *) &sys_clk);
#ifdef __APPLE__
    clock_gettime(CLOCK_MONOTONIC, &sys_clk);
#else
    clock_gettime(CLOCK_MONOTONIC, &sys_clk);
#endif

    ts = sys_clk.tv_sec;
    ts *= 1000;
    ts += sys_clk.tv_nsec / 1000000;
    return ts;
}

static inline void checkAlignment(unsigned int ptr)
{
	if (ptr % 4 != 0)
	{
		assert(0);
	}
}

static inline void checkObject(PMEDIA_BUFFER p)
{
	if (p == NULL)
	{
		assert(0);
	}
	if (p->magic1 != MEDIABUF_MAGIC1 || p->magic2 != MEDIABUF_MAGIC2)
	{
		assert(0);
	}
}

char *NK_MEDIABUFFER_name(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	return p->_name;
}


void NK_MEDIABUFFER_hock_entry_in(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_IN on_entry_in)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) pHandle;
	pool->on_entry_in = on_entry_in;
}

void NK_MEDIABUFFER_hock_entry_out(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_OUT on_entry_out)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) pHandle;
	pool->on_entry_out = on_entry_out;
}

void NK_MEDIABUFFER_hock_entry_clear(unsigned long const pHandle, fMEDIA_POOL_ON_ENTRY_CLEAR on_entry_clear)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) pHandle;
	pool->on_entry_clear = on_entry_clear;
}

void NK_MEDIABUFFER_hock_user_changed(unsigned long const pHandle, fMEDIA_POOL_ON_USER_CHANGED on_user_changed)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) pHandle;
	pool->on_user_changed = on_user_changed;
}

void NK_MEDIABUFFER_hock_pool_exhausted(unsigned long const pHandle, fMEDIA_POOL_ON_POOL_EXHAUSTED on_pool_exhausted)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) pHandle;
	pool->on_pool_exhausted = on_pool_exhausted;
}


static lpMB_USER InitUser()
{
	lpMB_USER _user = (lpMB_USER)calloc(1, sizeof(stMB_USER));
	if (_user)
	{
		_user->pool = NK_MB_INVALID_HANDLE;
		_user->userId = 0;
	}
	return _user;
}

unsigned long NK_MEDIABUFFER_init(const char *name,  int size, int max_user, void *buf, int bufsize)
{
	int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) malloc(sizeof(_MEDIA_BUFFER));
    if (!p) {
		MEDIABUF_TRACE("malloc failed1");
        return 0;
    }
	if (max_user > _MAX_MB_USER) {
		MEDIABUF_TRACE("new mb failed for maxuser is toobig %d/%d", max_user, _MAX_MB_USER);
		free(p);
		return 0;
	}

	size += sizeof(_BUFHDR); 
	p->bUseExter = 0;
    memset((void *) p, 0, sizeof(_MEDIA_BUFFER));
    if(buf != NULL && bufsize > 0)
    {
        p->_buf = (unsigned char *)buf;
        size = bufsize;
        p->bUseExter = 1;
    }
    else
    {
        p->_buf = (unsigned char *) malloc(size);
    }
    if (!p->_buf) {
		MEDIABUF_TRACE("malloc failed2");
        free((void *) p);
        return 0;
    }
	//checkAlignment((long long int)p->_buf);
	checkAlignment((uintptr_t)p->_buf);
	memset(p->_buf, 0, size);
    p->_lastwritepos = 0;
	p->bWriteStop = 0;
	p->bOverwriteEnable = 1;
    p->_bufsize = size;
	p->_writeBigId = 0;
	p->_writeposId = 0;
	p->_keyPos[0] = 0;
	p->_keySize[0] = 0;
	p->_MinorKeyPos[0] = -1;
	p->_writingPts = 0;
	p->magic1 = MEDIABUF_MAGIC1;
	p->magic2 = MEDIABUF_MAGIC2;
	p->uDeltaStatRangeTime = MAX_DELTA_KEEP_TIME_MS;
	if (name) snprintf(p->_name, sizeof(p->_name), "%s", name);
	p->_max_users = max_user;
	p->_users = (stMB_USER **)malloc(sizeof(lpMB_USER) * p->_max_users);
    if (!p->_users) {
		MEDIABUF_TRACE("malloc failed3");
		free(p->_buf);
		free(p);
        return 0;
    }
	for (i = 0; i < p->_max_users; i++)
	{
		p->_users[i] = InitUser();
	}
	p->_usr_op_lock = RWLOCK_create();
	p->_lock = RWLOCK_create();

	MEDIABUF_TRACE("NEW MB:%s %.2fMB(%d)@0x%p max_user:%d entrysize:%zu", p->_name, (double)size/1024/1024, size, p->_buf, max_user, sizeof(_BUFHDR));
    return (unsigned long) p;
}


/*
#include <stdint.h>  // for uintptr_t

unsigned long NK_MEDIABUFFER_init(const char *name, int size, int max_user, void *buf, int bufsize)
{
    int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) malloc(sizeof(_MEDIA_BUFFER));
    if (!p) {
        MEDIABUF_TRACE("malloc failed1");
        return 0;
    }

    if (max_user > _MAX_MB_USER) {
        MEDIABUF_TRACE("new mb failed for maxuser is toobig %d/%d", max_user, _MAX_MB_USER);
        free(p);
        return 0;
    }

    size += sizeof(_BUFHDR);
    p->bUseExter = 0;
    memset((void *) p, 0, sizeof(_MEDIA_BUFFER));

    if (buf != NULL && bufsize > 0) {
        p->_buf = (unsigned char *)buf;
        size = bufsize;
        p->bUseExter = 1;
    } else {
        p->_buf = (unsigned char *) malloc(size);
    }

    if (!p->_buf) {
        MEDIABUF_TRACE("malloc failed2");
        free((void *) p);
        return 0;
    }

    // Corrected: use uintptr_t to safely cast pointer to integer type
    checkAlignment((uintptr_t)p->_buf);

    memset(p->_buf, 0, size);
    p->_lastwritepos = 0;
    p->bWriteStop = 0;
    p->bOverwriteEnable = 1;
    p->_bufsize = size;
    p->_writeBigId = 0;
    p->_writeposId = 0;
    p->_keyPos[0] = 0;
    p->_keySize[0] = 0;
    p->_MinorKeyPos[0] = -1;
    p->_writingPts = 0;
    p->magic1 = MEDIABUF_MAGIC1;
    p->magic2 = MEDIABUF_MAGIC2;
    p->uDeltaStatRangeTime = MAX_DELTA_KEEP_TIME_MS;

    if (name)
        snprintf(p->_name, sizeof(p->_name), "%s", name);

    p->_max_users = max_user;
    p->_users = (stMB_USER **)malloc(sizeof(lpMB_USER) * p->_max_users);

    if (!p->_users) {
        MEDIABUF_TRACE("malloc failed3");
        free(p->_buf);
        free(p);
        return 0;
    }

    for (i = 0; i < p->_max_users; i++) {
        p->_users[i] = InitUser();
    }

    p->_usr_op_lock = RWLOCK_create();
    p->_lock = RWLOCK_create();

    MEDIABUF_TRACE("NEW MB:%s %.2fMB(%d)@0x%p max_user:%d entrysize:%zu",
                   p->_name, (double)size / 1024 / 1024, size, p->_buf, max_user, sizeof(_BUFHDR));

    return (unsigned long) p;
}
*/

static int mediabuffer_reset(PMEDIA_BUFFER p)
{
	int i;
    if (!p || ((intptr_t)p) == NK_MB_INVALID_HANDLE) {
        return -1;
    }

	p->_lastwritepos = 0;
	p->_writepos = 0;
	p->_writeposId = 0;
	p->_writeBigId = 0;
	p->_keyCount = 0;
	p->_curKeyNum = 0;
	p->_keyPos[0] = 0;
	p->_keySize[0] = 0;
	p->_keyPos[1] = 0;
	p->_keySize[1] = 0;
	p->_MinorKeyPos[0] = -1;
	p->_writing = 0;

	for (i = 0; i < p->_max_users; i++) {
		p->_users[i]->rdPos = 0;
		p->_readcount[i] = 0;
		p->_readlock[i] = 0;
		p->_readposId[i] = 0;
		p->_readVcount[i] = 0;
		p->_readpos[i] = 0;
		p->_readposNext[i] = -1;

		p->_overwriteread[i] = 1;

	}

	p->_lasttime = 0;
	p->_fps = 0;
	p->_bitrate = 0;
	p->_bitwritecount = 0;
	p->_lastwritecount = 0;
	p->_writepos_start = -1;
	return 0;

}


/*
static int mediabuffer_reset(PMEDIA_BUFFER p)
{
    int i;

    if (!p || ((intptr_t)p) == NK_MB_INVALID_HANDLE) {
        return -1;
    }

    p->_lastwritepos = 0;
    p->_writepos = 0;
    p->_writeposId = 0;
    p->_writeBigId = 0;
    p->_keyCount = 0;
    p->_curKeyNum = 0;
    p->_keyPos[0] = 0;
    p->_keySize[0] = 0;
    p->_keyPos[1] = 0;
    p->_keySize[1] = 0;
    p->_MinorKeyPos[0] = -1;
    p->_writing = 0;

    for (i = 0; i < p->_max_users; i++) {
        p->_users[i]->rdPos = 0;
        p->_readcount[i] = 0;
        p->_readlock[i] = 0;
        p->_readposId[i] = 0;
        p->_readVcount[i] = 0;
        p->_readpos[i] = 0;
        p->_readposNext[i] = -1;

        p->_overwriteread[i] = 1;
    }

    p->_lasttime = 0;
    p->_fps = 0;
    p->_bitrate = 0;
    p->_bitwritecount = 0;
    p->_lastwritecount = 0;
    p->_writepos_start = -1;

    return 0;
}
*/

static lpMB_USER GetReadIndex(unsigned long pHandle) {
    int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NULL;
    }
    for (i = 0; i < p->_max_users; i++) {
        if (!p->_isuse[i]) {
			p->_users[i]->pool = pHandle;
			p->_users[i]->userId = i;
            p->_overwriteread[i] = 1;//sync to newest key
            p->_isuse[i] = 1;
			p->_lastReadPts[i] = 0;
			p->_readposId[i] = 0;
			p->_readposVid[i] = 0;
			p->_readLastKeyId[i] = -1;
			p->_readlock[i] = 0;
			p->_readlock2[i] = 0;
			p->_readlockBlockFlag[i] = 0;
			p->_delayMs[i] = 0;
			p->_readcount[i] = 0;
			p->_readVcount[i] = 0;
			p->_readposNext[i] = -1;
			p->syncType[i] = 0;
			p->syncIntervalSec[i] = 0;
            return p->_users[i];
        }
    }
    return NULL;
}

/*
static void ClearReadIndex(lpMB_USER user) {
    if (!user) {
        return;
    }
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	if (user->userId < p->_max_users) {
		int i = user->userId;
		p->_isuse[i] = 0;
		user->pool = NK_MB_INVALID_HANDLE;
		user->userId = 0;
		user->rdPos = 0;

		p->_readcount[i] = 0;
		p->_readVcount[i] = 0;
		//p->_readlock[i] = 0;
		p->_readposId[i] = 0;
		p->_readposVid[i] = 0;
		p->_readpos[i] = 0;
		p->_readposNext[i] = -1;
		p->_overwriteread[i] = 1;
		p->preRecordSec[i] = 0;
		p->_readLastKeyId[i] = 0;
		p->syncType[i] = 0;
		p->syncIntervalSec[i] = 0;
	}
}
*/
static void ClearReadIndex(lpMB_USER user) {
    if (!user) {
        return;
    }

    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;

    // Check if pool is valid
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
        return;
    }

    // Check if userId is within valid range
    if (user->userId < 0 || user->userId >= p->_max_users) {
        return;
    }

    int i = user->userId;

    // Safely clear the read-related fields
    p->_isuse[i] = 0;
    user->pool = NK_MB_INVALID_HANDLE;
    user->userId = 0;
    user->rdPos = 0;
    p->_readcount[i] = 0;
    p->_readVcount[i] = 0;
    // p->_readlock[i] = 0;  // commented in original code, leaving as-is
    p->_readposId[i] = 0;
    p->_readposVid[i] = 0;
    p->_readpos[i] = 0;
    p->_readposNext[i] = -1;
    p->_overwriteread[i] = 1;
    p->preRecordSec[i] = 0;
    p->_readLastKeyId[i] = 0;
    p->syncType[i] = 0;
    p->syncIntervalSec[i] = 0;
}

static int GetReadUserCount(unsigned long pHandle) {
    int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	int num = 0;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return 0;
    }
    for (i = 0; i < p->_max_users; i++) {
        if (p->_isuse[i]) {
            num++;
        }
    }
    return num;
}

static int unlockRead(lpMB_USER user)
{
	if (!user)
		return -1;

    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	checkObject(p);

    if (index < 0 || index >= p->_max_users)
        return NK_MB_INVALID_INDEX;

    //MEDIABUF_DEBUG("unlock reader:%d @%u done!", index, p->_readpos[index]);
	if (p->_readlock2[index] && p->_lock)
	{
		//MEDIABUF_TRACE("mb:%s uid=%d unlock", p->_name, index);
		p->_readlock2[index] = 0;
		RWLOCK_UNLOCK(p->_lock);
	}
	AtomicSwap(0, &p->_readlock[index], p->_readlock[index]);
    return NK_MB_SUCCESS;
}


/*  */
/*
2019/1/28 */
static int lockRead(lpMB_USER user, int block)
{
	if (!user)
		return -1;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
		return NK_MB_INVALID_HANDLE;
	}
	checkObject(p);

	if (p->_readlock[index])
	{
		//usleep(1);
		//MEDIABUF_TRACE("mb:%s uid=%d unlock first", p->_name, index);
		unlockRead(user);
	}
	p->_readlockBlockFlag[index] = block;

	if (block) {
		int rlock = p->_readlock[index], wlock = p->_writelock;
		p->_readT1[index] = clock_ms();
		//while (p->_writelock) {
		//	MB_THREAD_WAITAWHILE();
		//}
		do {
			MB_THREAD_WAITAWHILE();
		} while(!__sync_bool_compare_and_swap ( &p->_readlock[index], p->_writelock, 1));
		if ((unsigned int )clock_ms() - p->_readT1[index] > 500) {
			MEDIABUF_TRACE("%s lock rtoolong %ums lock(r:%d,w:%d)", p->_name,
				(unsigned int )clock_ms() - p->_readT1[index], rlock, wlock);
		}
	} else {
		 if (!__sync_bool_compare_and_swap ( &p->_readlock[index], p->_writelock, 1)) {
			return -1;
		 }
	}

	return 0;
}

static int lockReadEx(lpMB_USER user)
{
	if (!user)
		return -1;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
		return NK_MB_INVALID_HANDLE;
	}
	checkObject(p);

	if (p->_readlock2[index])
	{
		unlockRead(user);
	}
	//MEDIABUF_TRACE("mb:%s uid=%d lock...", p->_name, index);
	if (p->_readlockBlockFlag[index]) {
		p->_readT1[index] = clock_ms();
		int rlock = p->_readlock[index], wlock = p->_writelock;
		do {
			if (RWLOCK_TRYRDLOCK(p->_lock) == 0)
			{
				break;
			}
			MB_THREAD_WAITAWHILE();
		}
		while(1);
		p->_readlock2[index] = 1;
		if ((unsigned int )clock_ms() - p->_readT1[index] > 100) {
			MEDIABUF_TRACE("%s lockEx rtoolong %ums lock(r:%d,w:%d)", p->_name,
				(unsigned int )clock_ms() - p->_readT1[index], rlock, wlock);
		}
	} else {
		if (RWLOCK_TRYRDLOCK(p->_lock) < 0)
		{
			return -1;
		}
		p->_readlock2[index] = 1;
	}

	return 0;
}



static void user_enter_critical(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;

	if (p->_usr_op_lock) {
		if (p->_usr_op_lock->wrlock(p->_usr_op_lock) == 0) {
			return;
		}
	}
	assert(0);
}

static void user_leave_critical(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;

	if (p->_usr_op_lock) {
		p->_usr_op_lock->unlock(p->_usr_op_lock);
	}
}


static unsigned long long readLatestVideoPts(lpMB_USER user)
{
    if (!user || !user->pool || user->pool == NK_MB_INVALID_HANDLE) {
        return 0;
    }

    PMEDIA_BUFFER p = (PMEDIA_BUFFER)user->pool;
    int index = user->userId;
    PBUFHDR lhdr = NULL;
    int lreadpos = 0;
    unsigned int lastid;
    unsigned long long latest_video_pts = 0;

    if (p->_keySize[0] <= 0) {
        goto __exit;
    }

    lhdr = (PBUFHDR) (p->_buf + p->_lastwritepos);
    if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId) {
        goto __exit;
    }

    if (lhdr->_buftype != NK_MB_FT_AUDIO) {
        latest_video_pts = lhdr->_timestamp;
        goto __exit;
    }

    lastid = lhdr->_id;
    lreadpos = lhdr->_prevpos;

    while (lreadpos >= 0 && lreadpos < p->_bufsize)  {
        lhdr = (PBUFHDR) (p->_buf + lreadpos);

        if (lhdr->_flag != _MB_ENTRY_MAGIC) {
            break;
        }

        if (lhdr->_id == 0) {
            /*first data*/
        }
        else if (lhdr->_prevpos >= p->_bufsize || lhdr->_id < p->_readposId[index] || lhdr->_prevpos == -1) {
            break;
        }

        if (lreadpos == p->_lastwritepos) {
            if (lhdr->_id > lastid) {
                break;
            }
        }
        else if (lhdr->_id >= lastid) {
            break;
        }

        if (lhdr->_buftype != NK_MB_FT_AUDIO) {
            latest_video_pts = lhdr->_timestamp;
            break;
        }

        if (lhdr->_id == 0) {
            break;
        }

        lreadpos = lhdr->_prevpos;
        lastid = lhdr->_id;
    }

__exit:
    MEDIABUF_DEBUG("%s] R[%d] found latest video-pts:%llu", p->_name, index, latest_video_pts);
    return latest_video_pts;
}

lpMB_USER NK_MEDIABUFFER_user_attach(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NULL;
    }
	if (p->_destroyLock) {
		return NULL;
	}
	checkObject(p);
	user_enter_critical(pHandle);
	lpMB_USER user = GetReadIndex(pHandle);
	char thrName[THREAD_NAME_lEN] = {0};
	prctl(PR_GET_NAME, (unsigned long)thrName);
	thrName[THREAD_NAME_lEN - 1] = '\0';
	if(NULL == user){
		MEDIABUF_TRACE("Media Pool(%s) is crowded(%d/%d) in %s", p->_name, GetReadUserCount(pHandle), p->_max_users, thrName);
	} else {
		MEDIABUF_TRACE("Media Pool(%s) user changed(+%d/%d) in %s", p->_name, GetReadUserCount(pHandle), p->_max_users, thrName);
	}
	if(p->on_user_changed){
		p->on_user_changed(p->_name, 1, GetReadUserCount(pHandle), p->_max_users);
	}
	user_leave_critical(pHandle);
	return user;
}

void NK_MEDIABUFFER_user_detach(lpMB_USER user)
{
	if(!user)
		return;
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) user->pool;
	unsigned long pHandle = (unsigned long)pool;
    if (!pHandle || pHandle == NK_MB_INVALID_HANDLE) {
        return;
    }
	if (pool->_destroyLock) {
		return;
	}
	checkObject(pool);
	pHandle = user->pool;
	user_enter_critical(pHandle);
	if (pool->_readlock) /*   */
	{
		unlockRead(user);
	}
	ClearReadIndex(user);
	if(pool->on_user_changed){
		MEDIABUF_TRACE("Media Pool(%s) user changed(-%d/%d)", pool->_name, GetReadUserCount(pHandle), pool->_max_users);
		pool->on_user_changed(pool->_name, 0, GetReadUserCount(pHandle), pool->_max_users);
	}
	user_leave_critical(pHandle);
}

int NK_MEDIABUFFER_user_sync(lpMB_USER user)
{
	if(!user)
		return -1;
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) user->pool;
	unsigned long pHandle = (unsigned long)pool;
    if (!pHandle || pHandle == NK_MB_INVALID_HANDLE) {
        return -1;
    }
	if (pool->_destroyLock) {
		return -1;
	}
	if (pool->_overwriteread[user->userId] == 0) {
		pool->_overwriteread[user->userId] = 1;

		pool->syncType[user->userId] = MEDIABUF_SYNC_WAIT_NEW_KEY;
		pool->syncIntervalSec[user->userId] = 0;
		//MEDIABUF_TRACE("sync");
	}
	return 0;
}

static void resync_all_users(PMEDIA_BUFFER p)
{
	if (p)
	{
		int i;
		MEDIABUF_TRACE("resync all users~~~~~~~~~~~~~~~~~~~~");
		do{
			int nwait = 0;
			for (i = 0; i < p->_max_users; i++) {
				if(p->_isuse[i] && p->_readlock[i]) {
					nwait++;
				}
			}
			if (nwait == 0) break;
			else MB_THREAD_WAITAWHILE();
		} while(1);

		for (i = 0; i < _MAX_MB_USER; i++)
		{
			p->_readposId[i] = 0;
			p->_overwriteread[i] = 1;
		}
	}
}

int NK_MEDIABUFFER_user_sync2(lpMB_USER user, int timeSec)
{
    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) user->pool;
	if (pool->_overwriteread[user->userId] == 0) {
		pool->_overwriteread[user->userId] = 1;
		MEDIABUF_TRACE("sync2 time:%d sec", timeSec);
	}
	pool->syncType[user->userId] = MEDIABUF_SYNC_WAIT_NEW_KEY;
	pool->preRecordSec[user->userId] = timeSec;
	if (timeSec > 0)
	{
		pool->EnablePreReocrd = 1;
	}
	if (timeSec == MEDIABUF_SYNC2_BUF_START)
	{
		pool->_readposId[user->userId] = 0;

		pool->syncType[user->userId] = MEDIABUF_SYNC2_BUF_START;
		pool->syncIntervalSec[user->userId] = 0;
	}
	if (timeSec == MEDIABUF_SYNC2_NEWEST_KEY)
	{
		pool->_readposId[user->userId] = 0;
		pool->preRecordSec[user->userId] = 0;

		pool->syncType[user->userId] = MEDIABUF_SYNC2_NEWEST_KEY;
		pool->syncIntervalSec[user->userId] = 0;
	}
	if (timeSec == MEDIABUF_SYNC2_LAST_KEY)
	{
		pool->_readposId[user->userId] = 0;
		pool->preRecordSec[user->userId] = 0;
//#if defined(SDK_PLATFORM_MSR621X)
//		pool->_readLastKeyId[user->userId] = 0;
//#endif
		pool->syncType[user->userId] = MEDIABUF_SYNC2_LAST_KEY;
		pool->syncIntervalSec[user->userId] = MEDIA_SYNC2_MAX_TIME;
	}
#ifdef WRITE_WRITE_LOG
	if (timeSec > 30)
	{
		const char *test_mb_name = "first_mbuff_of_main_stream";
		//const char *test_mb_name = "MB0";
		if (_pf_writelog == NULL  && (0 == strcmp(pool->_name, test_mb_name)) && pool->_writeposId > 10)
		{
			file_sync(_pf_writelog);
		}
	}
#endif
	return 0;
}

int NK_MEDIABUFFER_User_SyncNewKey(lpMB_USER user)
{
	if (user)
	{
	    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) user->pool;
		if (pool->_overwriteread[user->userId] == 0) {
			if (pool->_readLastKeyId[user->userId] != 0 && pool->_readLastKeyId[user->userId] != pool->_keyId[0])
			{
				MEDIABUF_TRACE("found new key and sync");
				pool->_overwriteread[user->userId] = 1;
				return 0;
			}
		}
	}
	return -1;
}

int NK_MEDIABUFFER_User_SetDelay(lpMB_USER user, int delayMs)
{
	if (user)
	{
	    PMEDIA_BUFFER pool = (PMEDIA_BUFFER) user->pool;
		if (pool && pool->_isuse[user->userId]) {
			pool->_delayMs[user->userId] = delayMs;
			return 0;
		}
	}
	return -1;
}

static void dump_all_data(lpMB_USER user)
{
#ifdef WRITE_WRITE_LOG
	if (!user)
		return;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;

	int lreadpos = 0;

	PBUFHDR lhdr = NULL;

	const char *test_mb_name = "first_mbuff_of_main_stream";
	//const char *test_mb_name = "MB0";
	if (_pf_writelog2 == NULL  && (0 == strcmp(p->_name, test_mb_name)))
	{
		_pf_writelog2 = file_new("/conf/21.log");

		file_write(_pf_writelog2,
			"id\tstart\tend\tsize\tpts\ttype\tprev\tnext\r\n");
	}


	while(1)
	{
		lhdr = (PBUFHDR) (p->_buf + lreadpos);
		if (lhdr->_flag != _MB_ENTRY_MAGIC)
		{
			MEDIABUF_TRACE("%s] R[%d] @pos=%d invalid entry(%x)", p->_name, index, lreadpos, lhdr->_flag);
			break;
		}


		if (_pf_writelog2 && (0 == strcmp(p->_name, test_mb_name)))
		{
			char szLine[256] = {0, };
			snprintf(szLine, sizeof(szLine), "%u\t%d\t%u\t%u\t%"PRIu64"\t%u\t%u\t%u\r\n",
				lhdr->_id, lreadpos, lreadpos+lhdr->_buflen, lhdr->_buflen, lhdr->_timestamp,
				lhdr->_buftype, lhdr->_prevpos, lhdr->_nextpos);
			file_write(_pf_writelog2, szLine);
		}

		lreadpos = lhdr->_nextpos;

		if (lreadpos >= p->_bufsize || lhdr->_nextpos == -1)
		{
			MEDIABUF_TRACE("%s] R[%d] @pos=%d next=%u toend", p->_name, index, lreadpos, lhdr->_nextpos);
			break;
		}
	}

	if (_pf_writelog2) file_close(_pf_writelog2);
#endif
}


static int _GetReadPositionWhenOverwrite(lpMB_USER user, int *nextpos, bool bNeedIFrame)
{
	if (!user)
		return -1;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;
	int keyNum = 0;
	int virKeyNum = 0;
	int entryNum = 0;
	PBUFHDR lhdr = NULL;
	int lreadpos = 0, lastpos = 0, lastidr = 0;;
	unsigned int key0Id = 0;
	int err = -1;
	unsigned int lastid;
	unsigned long long pts0 = 0, pts1 = 0, deta1 = 0, deta2 = 0, latest_video_pts = 0;
	int retry = 0;

	int tmp_pos = 0;
	if (!nextpos)
	{
		nextpos = &tmp_pos;
	}

    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
		err = -1;
		goto __fond_fail;
    }

	if (bNeedIFrame && p->_keySize[0] <= 0) {
		err = -2;
		goto __fond_fail;
	}


__retry:
	lhdr = (PBUFHDR) (p->_buf + p->_lastwritepos);
	if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId)
	{
		err = -3;
		goto __fond_fail;
	}

	key0Id = p->_keyId[0];

	pts1 = lhdr->_timestamp;
	lastid = lhdr->_id;

	if (lhdr->_buftype != NK_MB_FT_AUDIO) {
		latest_video_pts = lhdr->_timestamp;
	}
	else {
		latest_video_pts = readLatestVideoPts(user);
		if (latest_video_pts == 0) {
			latest_video_pts = lhdr->_timestamp;
		}
	}

	if (p->syncType[user->userId] == MEDIABUF_SYNC2_BUF_START)
	{
		lreadpos = p->_writepos_start;
		if (lreadpos == -1) lreadpos = 0;
		*nextpos = -1;
		MEDIABUF_DEBUG("%s] R[%d] overwrite sync2 start RP@%d 0MS, type=%u!", p->_name, index, lreadpos, lhdr->_buftype);
		return lreadpos;
	}

	if (p->preRecordSec[index] == -1)
	{
		lhdr = (PBUFHDR) (p->_buf);
		if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId)
		{
			err = -31;
			goto __fond_fail;
		}
		pts0 = lhdr->_timestamp;
		lreadpos = 0;
		*nextpos = -1;
		MEDIABUF_DEBUG("%s] R[%d] overwrite from start RP@%d 0MS, type=%u, pts=%"PRIu64"!",
			p->_name, index, lreadpos, lhdr->_buftype, lhdr->_timestamp);
		return lreadpos;
	}

	/* */
	if ((p->preRecordSec[index] == 0) || (pts1 == 0))
	{
		/*  */
		if (p->_readcount[index] == 0) /*  */
		{
			lreadpos = p->_keyPos[0];
			/*,iVI*/
			if (p->_MinorKeyPos[0] != -1)
			{
				*nextpos = p->_MinorKeyPos[0];
			}
		}
		else
		{	/*  reading .. */
			if (p->_MinorKeyPos[0] != -1)
			{
				if (p->_readLastKeyId[index] == p->_keyId[0])
				{
					lreadpos = p->_MinorKeyPos[0];
				}
				else  /* IGOPI  */
				{     /* 	p->_MinorKeyPos[0] syncVI*/
					lreadpos = p->_keyPos[0];
					*nextpos = p->_MinorKeyPos[0];
				}
			}
			else
			{
				lreadpos = p->_keyPos[0];
				*nextpos = p->_MinorKeyPos[0];
			}
		}
		MEDIABUF_DEBUG("%s] R[%d] overwrite found RP@%d 0MS!", p->_name, index, lreadpos);
		goto __checkreadpos;
		//return lreadpos;
	}

	if (p->_MinorKeyPos[0] != -1)
	{
		lreadpos = p->_MinorKeyPos[0];
	}
	else {
		lreadpos = p->_keyPos[0];
	}
	lastpos = lreadpos;
	while (lreadpos >= 0 && lreadpos < p->_bufsize)
	{
		lhdr = (PBUFHDR) (p->_buf + lreadpos);

		//MEDIABUF_DEBUG("%s] R[%d] cur id:%u (readid:%u) magic:%x", p->_name, index, lhdr->_id, p->_readposId[index], lhdr->_flag);
		if (lhdr->_id == 0) {
			/*first data*/
		}
		else if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_prevpos >= p->_bufsize
			|| lhdr->_id <= p->_readposId[index] || lhdr->_prevpos == -1 )
		{
			if ((lhdr->_buftype == NK_MB_FT_IFRAME) &&  ((lhdr->_prevpos == -1) || (lhdr->_id == p->_readposId[index])))
			{
				//printf("lreadpos:%d lastpos=%d\r\n", lreadpos, lastpos);
			}
			else {
				if (0 != lastidr) {
					///  mediabuffer II
					/// 52I
					lreadpos = lastidr;
				}
				else {
					lreadpos = lastpos;
				}
			}


//			MEDIABUF_TRACE("%s] R[%d] found reach invalid entry(flag=%x,prevpos=%d id=%d rpid:%d)", p->_name, index,
//				lhdr->_flag, lhdr->_prevpos, lhdr->_id, p->_readposId[index]);
//			MEDIABUF_TRACE("%s] R[%d] (len=%d,type=%d nextpos=%d pts:%lld)", p->_name, index,
//				lhdr->_buflen, lhdr->_buftype, lhdr->_nextpos, lhdr->_timestamp);
			//dump_all_data(user);
			break;
		}
		if (lreadpos == p->_lastwritepos)
		{
			if (lhdr->_id > lastid)
			{
				lreadpos = lastpos;
				MEDIABUF_TRACE("%s] R[%d] found reach invalid entry id(%u->%u)", p->_name, index, lastid, lhdr->_id);
				break;
			}
		}
		else
		{
			if (lhdr->_id >= lastid)
			{
				lreadpos = lastpos;
				//MEDIABUF_TRACE("%s] R[%d] found reach invalid entry id(%u->%u)", p->_name, index, lastid, lhdr->_id);
				break;
			}
		}


		if (lhdr->_timestamp < p->_lastReadPts[index])
		{
			lreadpos = lastpos;
			MEDIABUF_TRACE("%s] R[%d] found old data ,and then break(%"PRIu64"/%llu)", p->_name, index, lhdr->_timestamp, p->_lastReadPts[index]);
			break;
		}

		if (lhdr->_buftype == NK_MB_FT_IFRAME) keyNum++;
		else if (lhdr->_buftype == NK_MB_FT_REFTO_IFRAME) virKeyNum++;
		else entryNum++;

		//MEDIABUF_TRACE("%s] R[%d] lreadpos:%d pts:%lld (key:%d,vkey:%d, entry:%d)", p->_name, index, lreadpos, lhdr->_timestamp, keyNum, virKeyNum, entryNum);

		if (latest_video_pts != 0 && (latest_video_pts - lhdr->_timestamp) >= (unsigned long long)(p->preRecordSec[index] * 1000000ULL - 100000ULL))
		{
			MEDIABUF_TRACE("%s] R[%d] found reach time enough(key:%d,vkey:%d, entry:%d)", p->_name, index, keyNum, virKeyNum, entryNum);
			break;
		}

		if (virKeyNum > 0 && keyNum >= 2)
		{
			MEDIABUF_TRACE("%s] R[%d] found reach max keynum(key:%d, vkey:%d)", p->_name, index, keyNum, virKeyNum);
			break;
		}

		if (lhdr->_id == 0) {
			break;
		}
		if (lhdr->_buftype == NK_MB_FT_IFRAME) {
			lastidr = lreadpos;
		}

		lastpos = lreadpos;
		lreadpos = lhdr->_prevpos;
		lastid = lhdr->_id;
	}

	lhdr = (PBUFHDR) (p->_buf + lreadpos);
	deta1 = (latest_video_pts - lhdr->_timestamp)/1000;

	if (lhdr->_buftype == NK_MB_FT_IFRAME)
	{
		;
	}
	else if (lhdr->_buftype == NK_MB_FT_REFTO_IFRAME)
	{
		if(keyNum == 0)
		{
			*nextpos = lreadpos;
			lreadpos = p->_keyPos[0];
		}
		else
		{
			if (p->_keySize[1] > 0)
			{
				*nextpos = lreadpos;
				lreadpos = p->_keyPos[1];
				lhdr = (PBUFHDR)(p->_buf + lreadpos);
				if (lhdr->_flag != _MB_ENTRY_MAGIC)
				{
					lreadpos = p->_keyPos[0];
					*nextpos = p->_MinorKeyPos[0];
				}
			}
			else{
				*nextpos = lreadpos;
				lreadpos = p->_keyPos[0];
			}
		}
		/* check readpos */
	}
	else
	{
		err = -5;
		goto __fond_fail;
	}

__checkreadpos:
{
	if (p->_keyId[0] != key0Id)
	{
		MEDIABUF_TRACE("%s] R[%d] found corrupt key, retry:%d Key(%u/%u)", p->_name, index, retry, key0Id, p->_keyId[0]);
		if (retry++ <=1)
		{
			goto __retry; /*  */
		}
		else
		{
			err = -6;
			goto __fond_fail;
		}
	}

	unsigned int keyid = 0;
	int gopIndex = 0;
#define DEF_LIVE_TIME_DETA	(2500) /**/
#define DEF_TIME_DETA		(5100)
#define DEF_TIME_DETA_MAX	(10200)
	int timeDeta = DEF_LIVE_TIME_DETA;
	checkAlignment(lreadpos);
	lhdr = (PBUFHDR)(p->_buf + lreadpos);
	if (lhdr->_flag == _MB_ENTRY_MAGIC)
	{
		if  (lhdr->_id >= p->_writeposId) { /* */
			err = -7;
			goto __fond_fail;
		}
		if ((p->_readcount[index] > 0 && lhdr->_id <= p->_readposId[index]))
		{ /* , III */
			//MEDIABUF_DEBUG("readid:%u /%u", lhdr->_id, p->_readposId[index]);
			err = -8;
			goto __fond_fail;
		}

		if (p->syncType[index] == MEDIABUF_SYNC2_LAST_KEY && ((clock_ms()/1000 - p->_keySysPtsSec[0]) > p->syncIntervalSec[index]))
		{
			MEDIABUF_TRACE("%s R[%u] data is invalid to read,%llu-%llu delta:%llu(T%d)", p->_name, lhdr->_id,
				clock_ms()/1000, p->_keySysPtsSec[0], clock_ms()/1000 - p->_keySysPtsSec[0], p->syncIntervalSec[index]);
			err = -82;
			goto __fond_fail;
		}
	}
	if (lhdr->_flag != _MB_ENTRY_MAGIC || (p->_readposId[index] > 0 && lhdr->_id <= p->_readposId[index]))
	{
		//MEDIABUF_TRACE("%s] R[%d] found reach keynum(key:%d, vkey:%d)", p->_name, index, keyNum, virKeyNum);
		//MEDIABUF_TRACE("%s] R[%d] overwrite found RP@%d pts1=%lld TimeDeta(%lld,%lld)MS KeyList(%u,%u) MinorKey:%u!",
		//	p->_name, index, lreadpos, pts1, deta1, deta2, p->_keyPos[0], p->_keyPos[1], p->_MinorKeyPos[0]);
		MEDIABUF_TRACE("%s] R[%d] magic:0x%x nextpos:%u id(%u, rpid:%u) readpos:%d writepos:%u, writeID:%u key0pos:%u,%u keyid:%u,%u!",
			p->_name, index, lhdr->_flag, lhdr->_nextpos, lhdr->_id, p->_readposId[index], lreadpos, p->_writepos, p->_writeposId, p->_keyPos[0], p->_keyPos[1],  p->_keyId[0],  p->_keyId[1]);
		err = -9;
		goto __fond_fail;
	}
	keyid = lhdr->_id;
	deta2 = (latest_video_pts-lhdr->_timestamp)/1000;
	if (p->preRecordSec[index] > 0)
	{
		/*
		* +2GOP
		*/
		timeDeta = p->preRecordSec[index]*1000 + 2100;
		if(timeDeta < DEF_TIME_DETA_MAX)
		{
			timeDeta = DEF_TIME_DETA_MAX;
		}
	}
	else {
		if (p->_delayMs[index] > 0)
		{
			timeDeta = p->_delayMs[index];
		}
	}

	if ((p->_delayMs[index] > 0) &&
	    (p->syncType[index] == MEDIABUF_SYNC_WAIT_NEW_KEY) &&
		(deta2 > timeDeta) && (keyNum <= 1) &&
		(p->_MinorKeyPos[0] == -1) && (p->_MinorKeyPos[1] == -1))
	{
		/* IGOPI*/
		/* syncI*/
		MEDIABUF_TRACE("%s] R[%d] FoundTooOldIDR pts1=%llu TimeDeta(%llu,%llu) deta:%dMS ", p->_name, index, latest_video_pts, deta1, deta2, timeDeta);
		err = -10;
		p->preRecordSec[index] = 0; /*  */
		goto __fond_fail;
	}

	MEDIABUF_TRACE("%s] R[%d] overwrite found RP@%d pts1=%llu TimeDeta(%llu,%llu)MS KeyList(%u,%u) MinorKey:%u, type:%u!",
		p->_name, index, lreadpos, pts1, deta1, deta2, p->_keyPos[0], p->_keyPos[1], p->_MinorKeyPos[0], lhdr->_buftype);

	p->preRecordSec[index] = 0; /*  */

	if(p->_keyId[1] == keyid)
	{
		gopIndex = 1;
	}
	if (*nextpos == -1)
	{
		*nextpos = lhdr->_nextpos;
	}
	if (*nextpos != -1)
	{
		lhdr = (PBUFHDR) (p->_buf + *nextpos);
		if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId)
		{
			if (p->_MinorKeyPos[gopIndex] == -1)
			{
				if (gopIndex > 0) *nextpos = p->_keyPos[0];
				else *nextpos = -1;
			}
			else
			{
				if (p->_keyId[gopIndex] == key0Id)
				{
					*nextpos = p->_MinorKeyPos[gopIndex];
				} else {
					MEDIABUF_TRACE("%s] R[%d]-2 found corrupt key, retry:%d Key(%u/%u)", p->_name, index, retry, key0Id, p->_keyId[0]);
					lreadpos = p->_keyId[0];
					*nextpos = -1;
				}
			}
		}
	}
#if 0
	/**/
#define FIND_V_MAX_RETRY	(200)
	int tryf  = 0;
	while(*nextpos != -1 && tryf++ < FIND_V_MAX_RETRY){
		lhdr = (PBUFHDR) (p->_buf + *nextpos);
		if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId) {
			break;
		}
		if (lhdr->_buftype == NK_MB_FT_AUDIO)
		{
			*nextpos = lhdr->_nextpos;
		}
		else {
			break;
		}
	}
	if (*nextpos != -1)
	{
		lhdr = (PBUFHDR) (p->_buf + *nextpos);
		if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId) {
			*nextpos = -1;
		}
		if (lhdr->_buftype == NK_MB_FT_AUDIO)
		{
			*nextpos = -1;
		}
	}
#endif

	p->syncType[index] = MEDIABUF_SYNC_WAIT_NEW_KEY;
	p->syncIntervalSec[index] = 0;


	return lreadpos;
}

__fond_fail:
#if MEDIABUF_DEBUG_ENABLE
	MEDIABUF_TRACE("%s] R[%d] overwrite found FAIL @err=%d!", p->_name, index, err);
#endif
	return -1;

}


static int _ReadBuffer2_ex(lpMB_USER user, bool bGetReadPos, unsigned char **buf, unsigned char *pbuf2, unsigned int *pReadsize,
	int *pType, uint64_t *pTimestamp, uint64_t *pTimestamp2, bool bNeedIFrame)
{
	if (!user) {
		return -1;
	}
	if (lockReadEx(user) != 0)
	{
		return -1;/* trylock failed, retry later */
	}
	/* lock success */

	unsigned char *pBufStart , *pBufEnd;
	int err;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	int index = user->userId;
	int nextpos = -1;
	unsigned int nextid = 0;
	unsigned int curid =0, cur_vid = 0;
	int dataType = 0;
	uint64_t pts = 0, pts2 = 0;
	int isOverwriteBackup = 0;
	int lreadpos = 0;
    int rt = NK_MB_NO_BUFFER;
    PBUFHDR lhdr = NULL;
    bool continueProcessing = true;

    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }

	pBufStart = p->_buf;
	pBufEnd = p->_buf + p->_bufsize;
    
    // Rewritten while loop with proper condition and state updates
    while (continueProcessing) {
        lreadpos = p->_readpos[index];
        
        // Check if we need I-frame and conditions aren't met
        if (bNeedIFrame && p->_overwriteread[index] && p->_keySize[0] <= 0) {
            MEDIABUF_DEBUG("%s uid=%d no data2", p->_name, index);
            rt = NK_MB_NO_BUFFER;
            break;
        }

        // Check if read position equals write position (no data)
        if (lreadpos == p->_writepos) {
            MEDIABUF_DEBUG("%s uid=%d no data", p->_name, index);
            rt = NK_MB_NO_BUFFER;
            break;
        }

        // Handle overwrite case
        isOverwriteBackup = p->_overwriteread[index];
        if (p->_overwriteread[index]) {
            MEDIABUF_DEBUG("R found overwrite(%d, MB@%d!", p->_overwriteread[index], index);
            lreadpos = _GetReadPositionWhenOverwrite(user, &nextpos, bNeedIFrame);
            if (lreadpos == -1) {
                break;
            }
        }
        else {
            // Handle normal read position
            if (p->_readposNext[index] == -1) {
                lhdr = (PBUFHDR)(p->_buf + lreadpos);
                if (lhdr->_flag == _MB_ENTRY_MAGIC) {
                    if (lhdr->_nextpos == -1) {
                        MEDIABUF_DEBUG("%s uid=%d no data3", p->_name, index);
                        rt = NK_MB_NO_BUFFER;
                        break;
                    }
                    lreadpos = lhdr->_nextpos;
                } 
                else {
                    err = -11;
                    goto __fail_exit;
                }
            }
            else {
                lreadpos = p->_readposNext[index];
            }
        }

        lhdr = (PBUFHDR)(p->_buf + lreadpos);

        checkAlignment(lreadpos);
        
        // Validate header and buffer position
        if (lhdr->_flag != _MB_ENTRY_MAGIC
            || ((unsigned char *)lhdr < pBufStart || (unsigned char *)lhdr >= pBufEnd)
            || ((p->_readcount[index] > 0) && (p->_readposId[index] >= lhdr->_id || lhdr->_id >= p->_writeposId) && (p->syncType[index] != MEDIABUF_SYNC2_BUF_START))
            || (lhdr->_buflen >= p->_bufsize)) {
            
            if ((unsigned char *)lhdr < pBufStart || (unsigned char *)lhdr >= pBufEnd) {
                MEDIABUF_TRACE("%s.................Error Pos, uid=%d!", p->_name, index);
            }
            if (lhdr->_flag != _MB_ENTRY_MAGIC) {
                MEDIABUF_TRACE("%s---------Error Header, uid=%d readpos(%d) over:%d", p->_name, index, lreadpos, p->_overwriteread[index]);
            }
            if (p->_readposId[index] > lhdr->_id || lhdr->_id >= p->_writeposId) {
                MEDIABUF_TRACE("MB(%s) @ Read[%d] invalid(%u->%u) writeid:%u@%u", p->_name, index, p->_readposId[index],
                    lhdr->_id, p->_writeposId, p->_lastwritepos);
            }
            err = -2;
            goto __fail_exit;
        }

        // Check buffer size
        if ((pbuf2 != 0) && (*pReadsize < lhdr->_buflen)) {
            MEDIABUF_TRACE("ERROR: Buffer len too small %u/%u", *pReadsize, lhdr->_buflen);
            rt = NK_MB_TOO_SMALL;
            break;
        }

        // Check for discontinuity
        if (p->_readposId[index] > 0 && (p->_readposId[index]+1) != lhdr->_id) {
            MEDIABUF_TRACE("WARN %s R-UER:%d overwrite %u/%u(Lost:%u) readpos:%d type %u", p->_name, index, p->_readposId[index], lhdr->_id,
                lhdr->_id - p->_readposId[index], lreadpos, lhdr->_buftype);
            if (lhdr->_buftype == 0) {
                err = -4;
                goto __fail_exit;
            }
        }

        // Handle read position request
        if (bGetReadPos) {
            rt = 0;
            break;
        }

        // Set output parameters
        if (pReadsize) *pReadsize = lhdr->_buflen;
        if (pType) *pType = lhdr->_buftype;
        if (pTimestamp) *pTimestamp = lhdr->_timestamp;
        pts = lhdr->_timestamp;
        
        // Copy data or set buffer pointer
        if (pbuf2)
            memcpy(pbuf2, p->_buf+lreadpos+sizeof(_BUFHDR), lhdr->_buflen);
        else
            *buf = p->_buf + lreadpos + sizeof(_BUFHDR);
            
        curid = lhdr->_id;
        dataType = lhdr->_buftype;
        cur_vid = lhdr->_vid;

        if (nextpos == -1) {
            nextpos = lhdr->_nextpos;
        }

        MEDIABUF_DEBUG("%s\t User:%d readpos:%d(~%u) readID=%u next:%d", p->_name, index, lreadpos,
                lreadpos+sizeof(_BUFHDR)+lhdr->_buflen, lhdr->_id, nextpos);

        // Handle next position
        if (nextpos == -1) {
            pts2 = lhdr->_timestamp;

            if (pTimestamp2) {
                rt = NK_MB_NO_BUFFER;
                break;
            }
        }
        else {
            if (!(nextpos >= 0 && nextpos < p->_bufsize)) {
                err = -5;
                goto __fail_exit;
            }
            if (nextpos % 4 != 0) {
                err = -6;
                goto __fail_exit;
            }
            lhdr = (PBUFHDR)(p->_buf + nextpos);
            if (lhdr->_flag != _MB_ENTRY_MAGIC) {
                err = -7;
                goto __fail_exit;
            }
            nextid = lhdr->_id;
            if (nextid >= p->_writeposId) {
                err = -8;
                goto __fail_exit;
            }

            pts2 = lhdr->_timestamp;
        }

        if (pTimestamp2) *pTimestamp2 = pts2;

        // Update read position and counters
        p->_readposId[index] = curid;
        p->_readposVid[index] = cur_vid;
        AtomicSwap(lreadpos, &p->_readpos[index], p->_readpos[index]);
        AtomicInc(&p->_readcount[index]);
        if (dataType < NK_MB_FT_AUDIO) p->_readVcount[index]++;
        AtomicSwap(nextpos, &p->_readposNext[index], p->_readposNext[index]);

        p->_overwriteread[index] = 0;

        if (p->on_entry_out && pReadsize && (pbuf2 || (buf && *buf))) 
            p->on_entry_out(p->_name, pbuf2 ? pbuf2 : *buf, *pReadsize, 0);

        p->_lastReadPts[index] = pts;
        if (dataType == NK_MB_FT_IFRAME) {
            p->_readLastKeyId[index] = curid;
        }

        p->_currentReadId[index] = curid;
        
        // Calculate return value
        rt = p->_writeposId - 1 - curid;
        
        // We've successfully processed one buffer, exit the loop
        continueProcessing = false;
    }
	//MEDIABUF_DEBUG("mb:%s uid=%d readid:%u ret=%d", p->_name, index, p->_readposId[index], rt);
	if (p->_readlock2[index] && p->_lock)
	{
		//MEDIABUF_TRACE("mb:%s uid=%d unlock", p->_name, index);
		p->_readlock2[index] = 0;
		RWLOCK_UNLOCK(p->_lock);
	}

    // Release lock and return
    if (p->_readlock2[index] && p->_lock) {
        p->_readlock2[index] = 0;
        RWLOCK_UNLOCK(p->_lock);
    }

    if (bGetReadPos && rt >= 0) {
        return lreadpos;
    }

    return rt;

__fail_exit:
    p->_currentReadId[index] = -1;
    p->_overwriteread[index] = 1;
    if (p->_readlock2[index] && p->_lock) {
        p->_readlock2[index] = 0;
        RWLOCK_UNLOCK(p->_lock);
    }
    MEDIABUF_DEBUG("mb:%s uid=%d readid:%u err=%d read failed", p->_name, index, p->_readposId[index], err);
    return NK_MB_INVALID_HANDLE;
}


// static int _ReadBuffer2_ex(lpMB_USER user, bool bGetReadPos, unsigned char **buf, unsigned char *pbuf2, unsigned int *pReadsize,
// 	int *pType, uint64_t *pTimestamp, uint64_t *pTimestamp2, bool bNeedIFrame)
// {
// 	if (!user) {
// 		return -1;
// 	}
// 	if (lockReadEx(user) != 0)
// 	{
// 		return -1;/* trylock failed, retry later */
// 	}
// 	/* lock success */

// 	unsigned char *pBufStart , *pBufEnd;
// 	int err;
//     PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
// 	int index = user->userId;
// 	int nextpos = -1;
// 	unsigned int nextid = 0;
// 	unsigned int curid =0, cur_vid = 0;
// 	int dataType = 0;
// 	uint64_t pts = 0, pts2 = 0;
// 	int isOverwriteBackup = 0;
// 	int lreadpos = 0;

//     if (!p || user->pool == NK_MB_INVALID_HANDLE) {
//         return NK_MB_INVALID_HANDLE;
//     }

// 	pBufStart = p->_buf;
// 	pBufEnd = p->_buf + p->_bufsize;
//     int rt = NK_MB_NO_BUFFER;
//     /*
//     while (1) {
//         lreadpos = p->_readpos[index];
//         PBUFHDR lhdr = NULL;

// 	; II
// 		 if (bNeedIFrame && p->_overwriteread[index] && p->_keySize[0] <= 0) {
// 		 	MEDIABUF_DEBUG("%s uid=%d no data2", p->_name, index);
// 		 	rt = NK_MB_NO_BUFFER;
//             break;
//         }*/
	   
//    while(1) {
//     lreadpos = p->_readpos[index];
//     PBUFHDR lhdr = NULL;

//     if (bNeedIFrame && p->_overwriteread[index] && p->_keySize[0] <= 0) {
//         MEDIABUF_DEBUG("%s uid=%d no data2", p->_name, index);
//         rt = NK_MB_NO_BUFFER;
		
//         break;
//     }
//     // no other logic, no loop continuation condition or state update


// 		/**/
// 		if (lreadpos == p->_writepos) {
// 			//err = 1;
// 			MEDIABUF_DEBUG("%s uid=%d no data", p->_name, index);
// 			rt = NK_MB_NO_BUFFER;
// 			break;
// 		}

// 		//MEDIABUF_DEBUG("id(%d,%d) magic:0x%x overwrite:%d", lhdr->_id, p->_readposId[index], lhdr->_flag, p->_overwriteread[index]);
// 		isOverwriteBackup = p->_overwriteread[index];
// 		if (p->_overwriteread[index]) {
//             MEDIABUF_DEBUG("R found overwrite(%d, MB@%d!", p->_overwriteread[index], index);

// 			lreadpos = _GetReadPositionWhenOverwrite(user, &nextpos, bNeedIFrame);

// 			if(lreadpos == -1)
// 			{
// 				break;
// 			}
//         }
// 		else
// 		{

// 			if (p->_readposNext[index] == -1)
// 			{
// 				lhdr = (PBUFHDR) (p->_buf + lreadpos);
// 				if (lhdr->_flag == _MB_ENTRY_MAGIC) {
// 					if (lhdr->_nextpos == -1)
// 					{
// 						MEDIABUF_DEBUG("%s uid=%d no data3", p->_name, index);
// 						rt = NK_MB_NO_BUFFER;
// 						break; /* , */
// 					}
// 					lreadpos = lhdr->_nextpos;
// 				} else {
// 					err = -11;
// 					goto __fail_exit;
// 				}
// 			}
// 			else {
// 				lreadpos = p->_readposNext[index];
// 			}
// 		}

// 		lhdr = (PBUFHDR) (p->_buf + lreadpos);

// #if 0
// 		if (p->_readlock2[index] == 0)	{ /**/
// 			if (lreadpos != p->_readpos[index]) /*readpos*/
// 			{
// 				//AtomicSwap(lreadpos, &p->_readpos[index], p->_readpos[index]);
// 				AtomicSwap(lreadpos, &p->_readposNext[index], p->_readposNext[index]);
// 				p->_overwriteread[index] = 0;
// 				unlockRead(user);
// 				lockRead(user, 1);
// 			}

// 		}
// #endif

// 		checkAlignment(lreadpos);
// 		/**/
//         if (lhdr->_flag != _MB_ENTRY_MAGIC
// 			|| ((unsigned char *)lhdr < pBufStart || (unsigned char *)lhdr >= pBufEnd)
// 			|| ((p->_readcount[index] > 0) && (p->_readposId[index] >= lhdr->_id || lhdr->_id >= p->_writeposId) && (p->syncType[index] != MEDIABUF_SYNC2_BUF_START))
// 			|| (lhdr->_buflen >= p->_bufsize)) {
// 			if ((unsigned char *)lhdr < pBufStart || (unsigned char *)lhdr >= pBufEnd) {
// 				MEDIABUF_TRACE("%s.................Error Pos, uid=%d!", p->_name, index);
// 			}
// 			if (lhdr->_flag != _MB_ENTRY_MAGIC)
// 			{
// 	            MEDIABUF_TRACE("%s---------Error Header, uid=%d readpos(%d) over:%d", p->_name, index, lreadpos, p->_overwriteread[index]);
// 			}
// 			if (p->_readposId[index] > lhdr->_id || lhdr->_id >= p->_writeposId)
// 			{
// 				MEDIABUF_TRACE("MB(%s) @ Read[%d] invalid(%u->%u) writeid:%u@%u", p->_name, index, p->_readposId[index],
// 					lhdr->_id, p->_writeposId, p->_lastwritepos);
// 			}
// 			err = -2;
// 			goto __fail_exit;
//         }

// 		/*buffer*/
//         if ((pbuf2 != 0) && (*pReadsize < lhdr->_buflen)) {
//             MEDIABUF_TRACE("ERROR: Buffer len too small %u/%u", *pReadsize, lhdr->_buflen);
//             rt = NK_MB_TOO_SMALL;
// 			//err = -3;
//             break;
//         }

// 		/*264/265*/
// 		if (p->_readposId[index] > 0 && (p->_readposId[index]+1) != lhdr->_id) {
// 			MEDIABUF_TRACE("WARN %s R-UER:%d overwrite %u/%u(Lost:%u) readpos:%d type %u", p->_name, index, p->_readposId[index], lhdr->_id,
// 				lhdr->_id - p->_readposId[index], lreadpos, lhdr->_buftype);
// 			if (lhdr->_buftype == 0) {
// 				err = -4;
// 				goto __fail_exit;
// 			}
// 		}

// 		if (bGetReadPos) /*   */
// 		{
// 			//printf("GetReadpos=%d\r\n", lreadpos);
// 			rt = 0;
// 			break;
// 		}


//         if(pReadsize) *pReadsize = lhdr->_buflen;
//         if(pType) *pType = lhdr->_buftype;
//         if(pTimestamp) *pTimestamp = lhdr->_timestamp;
// 		pts = lhdr->_timestamp;
// 		if (pbuf2)
//         	memcpy(pbuf2,p->_buf+lreadpos+sizeof(_BUFHDR),lhdr->_buflen);
// 		else
//         	*buf = p->_buf + lreadpos + sizeof(_BUFHDR);
// 		curid = lhdr->_id;
// 		dataType = lhdr->_buftype;
// 		cur_vid = lhdr->_vid;

// 		if (nextpos == -1)
// 		{
// 			nextpos = lhdr->_nextpos;
// 		}

//         MEDIABUF_DEBUG("%s\t User:%d readpos:%d(~%u) readID=%u next:%d", p->_name, index, lreadpos,
//                 lreadpos+sizeof(_BUFHDR)+lhdr->_buflen, lhdr->_id, nextpos);


// 		if (nextpos == -1) /**/
// 		{
// 			pts2 = lhdr->_timestamp; /*2*/

// 			if (pTimestamp2) /**/
// 			{
// 				rt = NK_MB_NO_BUFFER;
// 				//err = -42;
// 				break;
// 			}
// 		}
// 		else {
// 			if (!(nextpos >= 0 && nextpos < p->_bufsize))
// 			{
// 				err = -5;
// 				goto __fail_exit;
// 			}
// 			if (nextpos % 4 != 0)
// 			{
// 				err = -6;
// 				goto __fail_exit;
// 			}
// 			lhdr = (PBUFHDR) (p->_buf + nextpos);
// 			if (lhdr->_flag != _MB_ENTRY_MAGIC)
// 			{
// 				err = -7;
// 				goto __fail_exit;
// 			}
// 			nextid = lhdr->_id;
// 			if (nextid >= p->_writeposId)
// 			{
// 				err = -8;
// 				goto __fail_exit;
// 			}

// 			pts2 = lhdr->_timestamp;
// 		}

// 		if(pTimestamp2) *pTimestamp2 = pts2;

// 		p->_readposId[index] = curid;
// 		p->_readposVid[index] = cur_vid;
//         AtomicSwap(lreadpos, &p->_readpos[index], p->_readpos[index]);
//         AtomicInc(&p->_readcount[index]);
// 		if (dataType < NK_MB_FT_AUDIO) p->_readVcount[index]++;
//         AtomicSwap(nextpos, &p->_readposNext[index], p->_readposNext[index]);

// 		p->_overwriteread[index] = 0;

// 		if (p->on_entry_out && pReadsize && (pbuf2 || (buf && *buf))) p->on_entry_out(p->_name, pbuf2 ? pbuf2 : *buf, *pReadsize, 0);
// 		//MEDIABUF_DEBUG("mb:%s uid=%d pos:%u readid:%u retok", p->_name, index, p->_readpos[index], p->_readposId[index]);

// 		p->_lastReadPts[index] = pts;
// 		if (dataType == NK_MB_FT_IFRAME)
// 		{
// 			p->_readLastKeyId[index] = curid;
// 		}

// 		p->_currentReadId[index] = curid;
//         //rt = NK_MB_SUCCESS;
// #if 0
//         rt = (p->_writingPts - pts); /* us*/
// 		if(rt > 100000000ULL) {
// 			rt = 100000000ULL;
// 		}
// #endif
// #if 1
// 		/*  */
// 		rt = p->_writeposId - 1 - curid;
// #endif
//         break;
//     }
// 	//MEDIABUF_DEBUG("mb:%s uid=%d readid:%u ret=%d", p->_name, index, p->_readposId[index], rt);
// 	if (p->_readlock2[index] && p->_lock)
// 	{
// 		//MEDIABUF_TRACE("mb:%s uid=%d unlock", p->_name, index);
// 		p->_readlock2[index] = 0;
// 		RWLOCK_UNLOCK(p->_lock);
// 	}

// 	if (bGetReadPos && rt >= 0) /*   */
// 	{
// 		return lreadpos;
// 	}

//     return rt;

// __fail_exit:
// 	p->_currentReadId[index] = -1;
// 	p->_overwriteread[index] = 1;
// 	if (p->_readlock2[index]  && p->_lock)
// 	{
// 		//MEDIABUF_TRACE("mb:%s uid=%d unlock", p->_name, index);
// 		p->_readlock2[index] = 0;
// 		RWLOCK_UNLOCK(p->_lock);
// 	}
// 	MEDIABUF_DEBUG("mb:%s uid=%d readid:%u err=%d read failed", p->_name, index, p->_readposId[index], err);
// //	if (err <= -5) {
// 		/* next is dirty, but current is ok */
// //		return NK_MB_INVALID_HANDLE;
// //	} else
// 		return NK_MB_INVALID_HANDLE;

// }

static int _ReadBuffer2(lpMB_USER user, bool bGetReadPos, unsigned char **buf, unsigned char *pbuf2, unsigned int *pReadsize,
	int *pType, uint64_t *pTimestamp, uint64_t *pTimestamp2)
{
	return _ReadBuffer2_ex(user, bGetReadPos, buf, pbuf2, pReadsize, pType, pTimestamp, pTimestamp2, true);
}


static int _update_keyframe_refkeyframe(unsigned long pHandle, unsigned int writePos, int pType)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p) {
        return 0;
    }
	if (pType == NK_MB_FT_REFTO_IFRAME)
	{
		/* Mediabuffer II,
			I*/
		if (pType == NK_MB_FT_REFTO_IFRAME)
		{
			p->_MinorKeyPos[0] = writePos;
			MEDIABUF_DEBUG("mb:%s update refkey@%u @idx=%u", p->_name, writePos, p->_writeposId);
		}

	}
	return 0;
}

static void _remove_list(unsigned int *list, int size)
{
	int i;
	for (i = size -2; i >= 0; i--)
	{
		list[i+1] = list[i];
	}
}

static int _update_keyframe(unsigned long pHandle, unsigned int writePos, int pType, unsigned int size)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p) {
        return 0;
    }

	if (writePos == 0)
	{
		p->_curKeyNum = p->_keyCount;
		p->_keyCount = 0;
	}

	if (pType == NK_MB_FT_IFRAME)
	{
		_remove_list(p->_keyPos, sizeof(p->_keyPos)/sizeof(p->_keyPos[0]));
		_remove_list(p->_keySize, sizeof(p->_keySize)/sizeof(p->_keySize[0]));
		_remove_list(p->_MinorKeyPos, sizeof(p->_MinorKeyPos)/sizeof(p->_MinorKeyPos[0]));
		_remove_list(p->_keyId, sizeof(p->_keyId)/sizeof(p->_keyId[0]));

		p->_keyPos[0] = writePos;
		p->_keySize[0] = size;
		p->_keyId[0] = p->_writeposId;
		p->_keySysPtsSec[0] = clock_ms()/1000;

		p->_MinorKeyPos[0] = -1; /* I */

		AtomicInc(&p->_keyCount);
	}
	return 0;
}


static inline bool _isOverwriteKeyFrame(PMEDIA_BUFFER p, int keyid, unsigned int writePos, unsigned int size)
{
	if ((writePos <= p->_keyPos[keyid] && ((writePos + size) > p->_keyPos[keyid]))
		|| (writePos >= p->_keyPos[keyid] && (writePos < (p->_keyPos[keyid] + p->_keySize[keyid]))))
	{
		MEDIABUF_DEBUG("mb:%s overwrite key", p->_name);
		return true;
	}
	return false;
}

static inline bool _isOverwriteUser(PMEDIA_BUFFER p, int uid, unsigned int writePos, unsigned int size)
{
	PBUFHDR phdr = NULL;
	PBUFHDR phdrNext = NULL;

	if (p->_readposNext[uid] != -1) {
		phdr = (PBUFHDR)(p->_buf + p->_readpos[uid]);
		phdrNext = (PBUFHDR)(p->_buf + p->_readposNext[uid]);
		if (phdr->_flag != _MB_ENTRY_MAGIC || phdrNext->_flag != _MB_ENTRY_MAGIC)
		{
			return true;
		}
		else {
			if ((writePos <= p->_readpos[uid] && ((writePos + size) > p->_readpos[uid]))
				||  ((writePos >= p->_readpos[uid]) && (writePos < (p->_readpos[uid] + phdr->_buflen + sizeof(_BUFHDR))))
				||  ((writePos >= p->_readposNext[uid]) && (writePos < (p->_readposNext[uid] + phdrNext->_buflen + sizeof(_BUFHDR))))
				||  ((writePos <= p->_readposNext[uid]) && ((writePos + size) > p->_readposNext[uid])))
			{
				MEDIABUF_DEBUG("mb:%s overwrite user[%d] writepos:%u readPos:%u,size:%u", p->_name, uid, writePos, p->_readpos[uid], phdr->_buflen);
				return true;
			}
		}
		return false;
	}
	else {
		phdr = (PBUFHDR)(p->_buf + p->_readpos[uid]);
		if (phdr->_flag != _MB_ENTRY_MAGIC)
		{
			return true;
		}
		else {
			if ((writePos <= p->_readpos[uid] && ((writePos + size) > p->_readpos[uid]))
				||	((writePos >= p->_readpos[uid]) && (writePos < (p->_readpos[uid] + phdr->_buflen + sizeof(_BUFHDR)))))
			{
				MEDIABUF_DEBUG("mb:%s overwrite user[%d] writepos:%u readPos:%u,size:%u", p->_name, uid, writePos, p->_readpos[uid], phdr->_buflen);
				return true;
			}
		}
		return false;
	}
}

static inline bool _isOverwriteUserEx(PMEDIA_BUFFER p, int uid, unsigned int originWritePos, unsigned int writePos, unsigned int size)
{
	/*
	 */
	if ((originWritePos <= p->_readpos[uid] && (writePos > p->_readpos[uid]))
		|| ((p->_readposNext[uid] != -1) && (originWritePos <= p->_readposNext[uid] && (writePos > p->_readposNext[uid]))))
	{
		MEDIABUF_DEBUG("mb:%s overwriteEx user[%d] writepos:%u->%u readPos:%u", p->_name, uid, originWritePos, writePos, p->_readpos[uid]);
		return true;
	}
	return false;
}

static bool _update_key_nextdata(PMEDIA_BUFFER p, unsigned int writePos, unsigned int size)
{
	bool ret = false;
	if (p)
	{
		int i;
		for (i = 0; i < sizeof(p->_keySize)/sizeof(p->_keySize[0]); i++)
		{
			if (p->_keySize[i] > 0) {
				if (_isOverwriteKeyFrame(p, i, writePos, size))
				{
					p->_keyPos[i] = 0;
					p->_keySize[i] = 0;
					p->_keyPtsUs[i] = 0;
					p->_keySysPtsSec[i] = 0;
					p->_MinorKeyPos[i] = -1;
					p->_keyId[i] = 0;
					ret = true;
				}
			}
		}

	}
	return ret;
}


#define DB_F_OVERWRITE			(0x01)
#define DB_F_NEXT_OVERWRITE		(0x02)
#define DB_F_SIMPLE_NEXT		(0x04)
#define DB_F_KEY_DATA			(0x08)
#define DB_F_REF_KEY_DATA		(0x10)
#define DB_F_BUF_END			(0x20)
typedef struct datablock
{
	unsigned int start;
	unsigned int size;
	unsigned int end;
	int flag;
}DataBlock_t;


static void _RemoveBlock(DataBlock_t *list, int listlen, int pos)
{
	int i;
	for (i = listlen - 2; i >= 0 && i >= pos; i--)
	{
		if (list[i].size > 0)
		{
			memcpy(&list[i+1], &list[i], sizeof(DataBlock_t));
		}
	}
}

static void _InsertBlockByInc(DataBlock_t *list, int listlen, unsigned int start, unsigned int size, int flags)
{
	int i;
	for (i = 0; i < listlen; i++)
	{
		if (list[i].size > 0)
		{
			if (start < list[i].start)
			{
				/*  */
				/* 1,  */
				_RemoveBlock(list, listlen, i);
				/* 2, */
				list[i].start = start;
				list[i].size = size;
				list[i].end = start + size;
				list[i].flag = flags;
				break;
			}
			//else if (start == list[i].start)
			//{
			//	break;
			//}
		}
		else
		{
			list[i].start = start;
			list[i].size = size;
			list[i].end = start + size;
			list[i].flag = flags;
			break;
		}
	}
}

static void _DumpBlock(DataBlock_t *list, int listlen)
{
#if 0
	return;
#else
	int i;
	for (i = 0; i < listlen; i++)
	{
		if (list[i].size)
		{
			printf("\tblock[%d] start(%u~%u) size:%u flags:%s,%s\r\n", i, list[i].start, list[i].end, list[i].size,
				(list[i].flag & DB_F_KEY_DATA) ? "key" : "p", (list[i].flag & DB_F_OVERWRITE) ? "overwrite" : "");
		}
	}
	printf("\r\n");
#endif
}


static int _computeInsertIdx(PMEDIA_BUFFER p, DataBlock_t *blocks, int writesize, int blockLen, int *initWritePos)
{
	PBUFHDR phdr;
	int i;
	int InsertIdx = -1;
	int wp = *initWritePos;
	int step = 0;

	if (wp > 0)
	{
		step = 1;
	}

__retry_with_step1:
	for ( i = 0; i < blockLen; i++)
	{
		if ((wp + writesize) <= blocks[i].start)
		{
			if (InsertIdx == -1) {
				InsertIdx = i;
			}
			break;
		}
		else
		{
			if ((wp <= blocks[i].start && ((wp + writesize) > blocks[i].start))
				|| (wp >= blocks[i].start && (wp < blocks[i].end)))
			{
				//wp = blocks[i].end;
				MEDIABUF_DEBUG("INFO overwrite @(%d,id=%u) @block(%d, %u(len=%u))", wp, p->_writeposId, i, blocks[i].start, blocks[i].size);

				blocks[i].flag |=  DB_F_OVERWRITE;
				phdr = (PBUFHDR) (p->_buf + blocks[i].start);
				if (i >= blockLen - 1) /* last one */
				{
					wp = 0;
					break;
				}
				else
				{
					if (step == 0 && blocks[i].flag & DB_F_SIMPLE_NEXT && phdr->_flag == _MB_ENTRY_MAGIC)
					{
						if (phdr->_nextpos + writesize > blocks[i+1].start)
						{
							blocks[i].flag |=  DB_F_NEXT_OVERWRITE;
							wp = blocks[i+1].end;
						}
						else
						{
							wp = phdr->_nextpos;
						}
					}
					else
					{
						wp = blocks[i].end;
					}
				}
			}
		}
	}

	if (InsertIdx == -1 && step == 0)
	{
		step = 1;
		goto __retry_with_step1;
	}

	*initWritePos = wp;
	return InsertIdx;
}

static int _computeInsertIdx2(PMEDIA_BUFFER p, DataBlock_t *blocks, int writesize, int blockLen, int *initWritePos)
{
	int init = *initWritePos;
	int idx = _computeInsertIdx(p, blocks, writesize, blockLen, initWritePos);

	if (idx == 0)
	{
		goto __find_success;
	}
	else if (idx == -1 && init == 0)
	{
		MEDIABUF_TRACE("eror %s:%d", __FUNCTION__, __LINE__);
		goto __find_fail;
	}
	else if (idx == -1)
	{
		MEDIABUF_DEBUG("warn not found, reset to buffer start ");
		/*  */
		*initWritePos = 0;
		int idx = _computeInsertIdx(p, blocks, writesize, blockLen, initWritePos);
		if (idx == -1)
		{
			/*  */
			MEDIABUF_TRACE("eror %s:%d", __FUNCTION__, __LINE__);
			goto __find_fail;
		}
	}

__find_success:
	if (init != *initWritePos)
	{
		//printf("Info, write pos adjust(%d->%d) @seq:%u\r\n", init, *initWritePos, p->_writeposId);
	}

	//printf("Info, write pos found(%d) @seq:%u\r\n", *initWritePos, p->_writeposId);

	return idx;

__find_fail:
{
	MEDIABUF_TRACE("warnning, write pos not found(init:%d, writesize:%d) lastpos:%u seq:%u", init, writesize, p->_lastwritepos, p->_writeposId);

	/*  */
	*initWritePos = -1;
	_DumpBlock(blocks, blockLen);
	return -1;
}
}

static int _ComputeWritePos(PMEDIA_BUFFER p, unsigned int pSize, int pType, unsigned long long curPts)
{
#define _MAX_DATABLOCK	(_MAX_MB_USER + 10)
	int i;
	DataBlock_t blocks[_MAX_DATABLOCK];
	DataBlock_t insertBlock;
	PBUFHDR phdr;
	int blockLen = 0;
	int InsertIdx = -1;
	int originWritePos = p->_writepos;
	int writePos = p->_writepos;
	int forceOverwrite = 0;

	insertBlock.start = p->_writepos;
	insertBlock.end = p->_writepos + pSize;
	insertBlock.size = pSize;

	memset(&blocks, 0, sizeof(blocks));

	if (p->_MinorKeyPos[0] == -1 && p->_MinorKeyPos[1] == -1)
	{
		/* VI,II */
		forceOverwrite = 1;
	}

__checkblock_retry:
	if (forceOverwrite == 0)
	{
		/* I   */
		if (p->_keySize[0] > 0)
		{
			blockLen++;
			_InsertBlockByInc(blocks, _MAX_DATABLOCK, p->_keyPos[0], p->_keySize[0], DB_F_KEY_DATA);
		}
		if (pType != NK_MB_FT_IFRAME && p->EnablePreReocrd)
		{
			if (p->_keySize[1] > 0 &&  curPts >= p->_keyPtsUs[0] && ((curPts - p->_keyPtsUs[0]) <= 2100000ULL))
			{
				/* I2I */
				blockLen++;
				_InsertBlockByInc(blocks, _MAX_DATABLOCK, p->_keyPos[1], p->_keySize[1], DB_F_KEY_DATA);
			}
		}
	}
	for (i = 0; i < _MAX_MB_USER; i++)
	{
		if (p->_isuse[i] && p->_readlock[i])
		{
			int curRP = p->_readpos[i]; /*unlock*/
			int nextRP = p->_readposNext[i];
	        phdr = (PBUFHDR) (p->_buf + curRP);
			if (phdr->_flag == _MB_ENTRY_MAGIC)
			{
				_InsertBlockByInc(blocks, _MAX_DATABLOCK, curRP, (phdr->_buflen + 3)/4*4 + sizeof(_BUFHDR), DB_F_SIMPLE_NEXT);
			}
			blockLen++;
#if 0
			if ((curRP != nextRP) && (p->_readposNext[i] != -1)) {
				phdr = (PBUFHDR) (p->_buf + nextRP);
				if (phdr->_flag == _MB_ENTRY_MAGIC)
				{
					_InsertBlockByInc(blocks, _MAX_DATABLOCK, nextRP, (phdr->_buflen + 3)/4*4 + sizeof(_BUFHDR), DB_F_SIMPLE_NEXT);
				}
				blockLen++;
			}
#endif

		}
	}
	if (blockLen > 0)
	{
		_InsertBlockByInc(blocks, _MAX_DATABLOCK, p->_bufsize, 4, DB_F_BUF_END);

		blockLen = 0;
		for ( i = 0; i < _MAX_DATABLOCK; i++)
		{
			if (blocks[i].size > 0)
			{
				//printf("\tblock[%d] @%u~%u len:%d\r\n", i, blocks[i].start, blocks[i].end, blocks[i].size);
				blockLen++;
			}
		}

		#if MEDIABUF_DEBUG_ENABLE
		_DumpBlock(blocks, _MAX_DATABLOCK);
		#endif
	}


	//if (writePos < 0 || writePos >= p->_bufsize) {
	//	writePos = 0;
	//}
	if (blockLen == 0)
	{
		/* 00 */
		if (writePos + pSize > p->_bufsize)
		{
			writePos = 0;
		}
	}
	else {
		InsertIdx = _computeInsertIdx2(p, blocks, pSize, blockLen, &writePos);
	}

	if ((writePos == -1) && (forceOverwrite == 0))
	{
		forceOverwrite = 1;
		/*  */
		MEDIABUF_TRACE("Warning: %s invalid lwritepos:%d/%u lastpos:%u idx=%d blocklen=%d", p->_name, writePos, p->_bufsize, p->_lastwritepos, InsertIdx, blockLen);
		MEDIABUF_TRACE("Warning: %s you should enlarge buffer size or reduce pre-record time", p->_name);
		goto __checkblock_retry;
	}

	if (writePos < 0 || writePos >= p->_bufsize) {
		MEDIABUF_TRACE("Error: %s invalid lwritepos:%d/%u lastpos:%u idx=%d blocklen=%d", p->_name, writePos, p->_bufsize, p->_lastwritepos, InsertIdx, blockLen);
		return -1;
	}



	if (writePos != -1)
	{
		if (writePos % 4 != 0)
		{
			_DumpBlock(blocks, _MAX_DATABLOCK);
		}
		checkAlignment((unsigned int)writePos);

		/*   */
		for (i = 0; i < p->_max_users; i++)
		{
			if (p->_isuse[i] && p->_readlock[i])
			{
				if (_isOverwriteUser(p, i, writePos, pSize))
				{
					AtomicInc(&p->_overwriteread[i]);
				}
			}
		}

		/* I,I */
		_update_key_nextdata(p, writePos, pSize);
	}


	//printf("compute pos:%d blocklen:%d type:%d\r\n",writePos, blockLen, pType);

	if (p->_writeposId == 0 && p->_writepos_start == -1) {
		p->_writepos_start = writePos;
	}

	return writePos;
}


static int _WriteBufferStart2(unsigned long pHandle, unsigned int pSize, int pType, unsigned long long PtsUs)
{
#define _W_WAIT_R_1
//#define _W_WAIT_R_2
//#define _W_WAIT_R_3
	int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	unsigned int pSizeBak = pSize;
	pSize = (pSize + 3)/4;
	pSize *= 4;
    if (!p) {
        return NK_MB_INVALID_HANDLE;
    }
	checkObject(p);

	unsigned int lwritepos;
    PBUFHDR phdr;
	unsigned int _t1 = clock_ms();

	if (p->_writelock2)
	{
		/* */
		RWLOCK_UNLOCK(p->_lock);
		p->_writelock2 = 0;
	}

	//MEDIABUF_TRACE("MB%s wrlock...", p->_name);
	if (0 != RWLOCK_WRLOCK(p->_lock)) {
		MEDIABUF_TRACE("MB%s wrlock...failed", p->_name);
		return -1;
	}
	p->_writelock2 = 1;

	p->_writelock = 1;
	//MEDIABUF_TRACE("MB%s wrlock...done", p->_name);

	unsigned int _t2 = clock_ms();
	if (_t2 - _t1 > 500) {
		MEDIABUF_TRACE("MB%s wait wtoolong %u", p->_name, _t2 - _t1);
	}

	/*  */
	lwritepos = _ComputeWritePos(p, pSize + sizeof(_BUFHDR), pType, PtsUs);
	if (lwritepos == -1)
	{
		MEDIABUF_TRACE("Error: %s findwritepos failed", p->_name);
		goto __failed_exit;
	}

	/**/
	if ((p->bOverwriteEnable == 0) && (p->bWriteStop == 0)) {
		if (p->_writeposId > 0 && (lwritepos < p->_lastwritepos))
		{
			p->bWriteStop = 1;
			MEDIABUF_TRACE("WARN: MB%s overwrite, pos(%u->%u) pts:%llu T:%d, stop write!", p->_name, p->_lastwritepos, lwritepos, PtsUs, pType);
			goto __failed_exit;
		}
	}

	/*  nextpos */
    phdr = (PBUFHDR) (p->_buf + p->_lastwritepos);
    AtomicSwap(lwritepos, &phdr->_nextpos, phdr->_nextpos);

	/*  */
	memset(&p->_wrBufHdr, 0, sizeof(_BUFHDR));
	p->_wrBufHdr._flag = _MB_ENTRY_MAGIC;
	p->_wrBufHdr._buftype = pType;
	p->_wrBufHdr._id = p->_writeposId;
	p->_wrBufHdr._vid = 0;
	if (pType < NK_MB_FT_AUDIO) {
		p->_wrBufHdr._vid = p->_writeposVid;
	} else {
		if (p->_writeposVid > 0) {
			p->_wrBufHdr._vid = p->_writeposVid - 1; /* VID */
		}
	}
	p->_wrBufHdr._buflen = pSizeBak;
	p->_wrBufHdr._timestamp = PtsUs;
    p->_wrBufHdr._prevpos = p->_lastwritepos;
	if (p->_wrBufHdr._prevpos == 0 && p->_writeBigId == 0 && p->_writeposId == 0)
	{
		p->_wrBufHdr._prevpos = -1;
	}
	p->_wrBufHdr._nextpos  = -1; /*  */
	if (pType == NK_MB_FT_IFRAME || pType == NK_MB_FT_REFTO_IFRAME)
	{
		if (p->_MinorKeyPos[0] != -1)
		{
		    p->_wrBufHdr._prevpos = p->_MinorKeyPos[0];
		}
		else
		{
			if (p->_keySize[0] > 0)
			{
		    	p->_wrBufHdr._prevpos = p->_keyPos[0];
			}
			else
			{
				p->_wrBufHdr._prevpos = -1;
			}
		}
	}

	/*  */
	memcpy(p->_buf +  lwritepos, &p->_wrBufHdr, sizeof(_BUFHDR));

	/*  */
	if (pType == NK_MB_FT_IFRAME || lwritepos == 0) {
		_update_keyframe(pHandle, lwritepos, pType, pSize  + sizeof(_BUFHDR));
		if (pType == NK_MB_FT_IFRAME) p->_keyPtsUs[0] = PtsUs;
	}
	else if (pType == NK_MB_FT_REFTO_IFRAME)
	{
		_update_keyframe_refkeyframe(pHandle, lwritepos, pType);
	}

	p->_writing = 1;
	p->_writeposTmp = lwritepos;
	p->_writeposTmp2 = lwritepos + sizeof(_BUFHDR) + pSize;
	p->_writingPos  = lwritepos + sizeof(_BUFHDR);
	p->_writingPts = PtsUs;

#ifdef WRITE_WRITE_LOG
	const char *test_mb_name = "first_mbuff_of_main_stream";
	//const char *test_mb_name = "MB0";
	if (_pf_writelog == NULL  && (0 == strcmp(p->_name, test_mb_name)))
	{
		_pf_writelog = file_new("/conf/1.log");

		file_write(_pf_writelog,
			"id\tstart\tend\tsize\tb-size\tpts\ttype\tlast-pos\r\n");
	}

	if (_pf_writelog && (0 == strcmp(p->_name, test_mb_name)))
	{
		char szLine[256] = {0, };
		/* id pos~posEnd size */
		snprintf(szLine, sizeof(szLine), "%u\t%u\t%u\t%u\t%u\t%llu\t%d\t%u\r\n",
			p->_writeposId, lwritepos, p->_writeposTmp2, pSize, pSizeBak, PtsUs, pType, p->_lastwritepos);
		file_write(_pf_writelog, szLine);
	}
#endif

	return 0;

__failed_exit:
	if (p->_writelock2)
	{
		RWLOCK_UNLOCK(p->_lock);
		p->_writelock2 = 0;
	}
	return -1;
}


static int _WriteAppend(unsigned long pHandle, unsigned char *pBuf, int pSize)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_writing == 0) {
		return NK_MB_INVALID_HANDLE;
	}
	if ((p->_writingPos + pSize) > (p->_writeposTmp + sizeof(_BUFHDR) + p->_wrBufHdr._buflen))
	{
		MEDIABUF_TRACE("eror %s:%d", __FUNCTION__, __LINE__);
		return NK_MB_INVALID_HANDLE;
	}
    memcpy(p->_buf + p->_writingPos, (void *) pBuf, pSize);
	p->_writingPos += pSize;

	if (p->_writingPos > p->_writeposTmp2)
	{
		MEDIABUF_TRACE("eror %s:%d, append toobig %u~%u size:%d id=%u", __FUNCTION__, __LINE__,
			p->_writeposTmp, p->_writeposTmp2, pSize, p->_wrBufHdr._id);
	}
	return 0;
}

static int _WriteBufferStop(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	unsigned long long _t_now = 0, _t_delta = 0, _pts_delta = 0;

    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_writing == 0) {
		return NK_MB_INVALID_HANDLE;
	}

	p->_writing = 0;
	p->_writingPos = 0;

    AtomicSwap(p->_writeposTmp2, &p->_writepos, p->_writepos);
    AtomicSwap(p->_writeposTmp, &p->_lastwritepos, p->_lastwritepos);

	//DIABUF_TRACE("%s entry:%u @pos:%u last:%u key:(%s)", p->_name, p->_writeposId,
	//->_writepos, p->_lastwritepos,  (p->_wrBufHdr._buftype == NK_MB_FT_IFRAME) ? " <<KEY>> " : "P");
	//printf("[%u@%u]\r\n", p->_writeposId, p->_writepos);

	if (p->on_entry_in) p->on_entry_in(p->_name, p->_writeposTmp + p->_buf, p->_wrBufHdr._buflen, p->_wrBufHdr._flag);

	p->_writeposTmp = 0;
	p->_writeposTmp2 = 0;
	AtomicInc(&p->_writeposId);
	if (p->_writeposId == 0) {
		p->_writeBigId++;
		AtomicInc(&p->_writeposId);
		/* reset all reposid */
		resync_all_users(p);
	}

	_t_now = clock_ms();

	if (p->_wrBufHdr._buftype < NK_MB_FT_AUDIO)
	{
		AtomicInc(&p->_writeposVid);
	}

	if (p->_wrBufHdr._buftype < NK_MB_FT_AUDIO)
	{
		/*              */



		/*  */
		_t_delta = _t_now - p->_lasttime2V;

		if (p->uAverageRxUpdTime == 0)
		{
			p->uAverageRxUpdTime = _t_now;
			p->uAverageRxDeltaTmp = 0;
			p->uRxCounter = 0;
			p->uLossFrameCounterTmp = 0;
			p->uLossPtsCounterTmp = 0;
			p->maxRxDelta2Tmp = 0;
		}

		if (p->bFrameTimeLogEn) {
			MEDIABUF_TRACE("%s [%u] pts=%"PRIu64" delta=%llu type=%s @%llu", p->_name, p->_writeposId, p->_wrBufHdr._timestamp, _t_delta,
				(p->_wrBufHdr._buftype == NK_MB_FT_IFRAME) ? " <<KEY>> " : "P", _t_now/1000);
		}

		if (_t_delta > p->maxRxDelta  && _t_delta < MAX_VALID_DELTA_TIME_MS) {
			p->maxRxDelta= _t_delta;
			p->maxRxUpdTime = _t_now;

			MEDIABUF_TRACE("%s Update delta=%llu(max=%d) type=%s @%llu", p->_name, p->maxRxDelta, MAX_VALID_DELTA_TIME_MS,(p->_wrBufHdr._buftype == NK_MB_FT_IFRAME) ? " <<KEY>> " : "P", _t_now/1000);
		}
		if (_t_delta > p->maxRxDelta2Tmp  && _t_delta < MAX_VALID_DELTA_TIME_MS) {
			p->maxRxDelta2Tmp= _t_delta;
			//MEDIABUF_TRACE("%s Update delta=%lld(max=%d) type=%s @%lld", p->_name, p->maxRxDelta, MAX_VALID_DELTA_TIME_MS,(p->_wrBufHdr._buftype == NK_MB_FT_IFRAME) ? " <<KEY>> " : "P", _t_now/1000);
		}
		if (_t_delta > MAX_VALID_DELTA_TIME_MS)
		{
			MEDIABUF_TRACE("%s delta=%llu(max=%d) type=%s @%llu", p->_name, _t_delta, MAX_VALID_DELTA_TIME_MS,(p->_wrBufHdr._buftype == NK_MB_FT_IFRAME) ? " <<KEY>> " : "P", _t_now/1000);
		}

		_t_delta = _t_now - p->maxRxUpdTime;
		if (_t_delta >  p->uDeltaStatRangeTime)
		{
			p->maxRxDelta = p->maxRxDelta2;
			p->maxRxUpdTime = _t_now;
			MEDIABUF_TRACE("%s Clear delta maxRange=%d @%llu, ", p->_name, p->uDeltaStatRangeTime, _t_now/1000);
		}

		/*  */
		_t_delta = _t_now - p->_lasttime2V;


		if (p->_lasttime2V != 0 && _t_delta <  MAX_VALID_DELTA_TIME_MS) {
			p->uAverageRxDeltaTmp += _t_delta;
			p->uRxCounter++;
		}

		if (p->_wrBufHdr._timestamp > p->uLastVFramePts)
		{
			_pts_delta = p->_wrBufHdr._timestamp - p->uLastVFramePts;
			if (_pts_delta > 1000*1000) {
				if (_pts_delta < 10*1000*1000) {
					p->uLossFrameCounterTmp++;
					p->uLossPtsCounterTmp += p->_wrBufHdr._timestamp - p->uLastVFramePts;
				}

				MEDIABUF_TRACE("%s LossTime=%llu Counter=%d(last=%d) @%llu", p->_name, _pts_delta,
					p->uLossFrameCounterTmp, p->uLossFrameCounter, _t_now/1000);
			}
		}

		_t_delta = _t_now - p->uAverageRxUpdTime;
		if (_t_delta > p->uDeltaStatRangeTime)
		{
			p->uAverageRxUpdTime = _t_now;
			if (p->uRxCounter) p->uAverageRxDelta = p->uAverageRxDeltaTmp/p->uRxCounter;
			else p->uAverageRxDelta = 0;
			p->uAverageRxDeltaTmp = 0;
			p->uLossFrameCounter = p->uLossFrameCounterTmp;
			p->uLossFrameCounterTmp = 0;
			p->uLossPtsCounter = p->uLossPtsCounterTmp;
			p->uLossPtsCounterTmp = 0;
			p->maxRxDelta2 = p->maxRxDelta2Tmp;
			p->maxRxDelta2Tmp = 0;
			MEDIABUF_TRACE("%s MaxDelta=%llu LossTime=%lluMs Counter=%d(last=%d) @%llu", p->_name, p->maxRxDelta,
				p->uLossPtsCounter/1000/1000, p->uLossFrameCounterTmp, p->uLossFrameCounter, _t_now/1000);
		}

		p->uLastVFramePts = p->_wrBufHdr._timestamp;
		p->_lasttime2V = _t_now;
	}
	p->_lasttime2 = _t_now;



	/* debug info */
	p->_bitwritecount += p->_wrBufHdr._buflen;
	if(!p->_lasttime) {
		p->_lasttime = clock_ms();
		p->_lastwritecount = p->_writeposId;
	}
	else
	{
		uint32_t durationtime = clock_ms() - p->_lasttime;
		if(durationtime>1000)
		{
			p->_lasttime = clock_ms();
			int lfps = (int)((p->_writeposId-p->_lastwritecount)/((float)durationtime/1000.0f));
			p->_fps = lfps;
			p->_lastwritecount = p->_writeposId;
			int lcount = (int)(p->_bitwritecount/((float)durationtime/1000.0f));
			p->_bitrate = lcount;
			p->_bitwritecount = 0;
		}
	}


	AtomicSwap(0, &p->_writelock, p->_writelock);
	if (p->_writelock2) {
		p->_writelock2 = 0;
		RWLOCK_UNLOCK(p->_lock);
	}


	return 0;
}

int NK_MEDIABUFFER_in(unsigned long const pool, const void *data, size_t data_size, size_t key_flag, bool wait_block, unsigned long long PtsUs)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pool;
    if (!p || pool == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_destroyLock) {
        return NK_MB_INVALID_HANDLE;
	}
	if (0 == _WriteBufferStart2(pool, data_size, key_flag, PtsUs)) {
		_WriteAppend(pool, (unsigned char *)data, data_size);
		_WriteBufferStop(pool);
		return 0;
	}
	return -1;
}

int NK_MEDIABUFFER_in_request(unsigned long const pHandle, size_t data_size, size_t key_flag, bool wait_block, unsigned long long PtsUs)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return NK_MB_INVALID_HANDLE;
	}
	if (p->_destroyLock) {
	   return NK_MB_INVALID_HANDLE;
	}
	if (data_size + sizeof(_BUFHDR) > p->_bufsize) {
		MEDIABUF_TRACE("buffer too small or data too big");
		return NK_MB_INVALID_HANDLE;
	}

	return _WriteBufferStart2(pHandle, data_size, key_flag, PtsUs);
}

int NK_MEDIABUFFER_in_append(unsigned long const pHandle, const void *data_piece, size_t data_piece_size)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return NK_MB_INVALID_HANDLE;
	}
	if (p->_destroyLock) {
	   return NK_MB_INVALID_HANDLE;
	}

	return _WriteAppend(pHandle, (unsigned char *)data_piece, data_piece_size);
}

int NK_MEDIABUFFER_in_commit(unsigned long const pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!pHandle || pHandle == NK_MB_INVALID_HANDLE) {
	   return NK_MB_INVALID_HANDLE;
	}
	if (p->_destroyLock) {
	   return NK_MB_INVALID_HANDLE;
	}

	return _WriteBufferStop(pHandle);
}

void NK_MEDIABUFFER_Free(unsigned long pHandle) {
    int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return;
    }
	AtomicInc(&p->_destroyLock);
	/* */
	while(p->_writelock || p->_writing)
	{
		MB_THREAD_WAITAWHILE();
	}
	AtomicInc(&p->_writelock); /*  */
	resync_all_users(p); /*  */

	RWLOCK_release(p->_usr_op_lock);
	RWLOCK_release(p->_lock);
	if(p->bUseExter == 0)
	{
		free(p->_buf);
	}
	p->_buf = NULL;
}


void NK_MEDIABUFFER_deinit(unsigned long pHandle) {
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return;
    }
    NK_MEDIABUFFER_Free(pHandle);
	if (p)
	{
    	free(p);
	}
}




int NK_MEDIABUFFER_out_lock(lpMB_USER user, int block)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	if (!p || user->pool == NK_MB_INVALID_HANDLE) {
		return -1;
	}
	if (p->_destroyLock) {
		return -1;
	}

	return lockRead(user, block);
}

void NK_MEDIABUFFER_out_unlock(lpMB_USER user)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
        return;
    }
	if (p->_destroyLock) {
		return;
	}

	unlockRead(user);
}

int NK_MEDIABUFFER_out(lpMB_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size, uint64_t *pts1, uint64_t *pts2)
{
	return NK_MEDIABUFFER_out_ex(user, ret_data_ptr, ret_data, ret_size, pts1, pts2, true);
}

int NK_MEDIABUFFER_out_ex(lpMB_USER user, void **ret_data_ptr, void *ret_data, size_t *ret_size, uint64_t *pts1, uint64_t *pts2, bool need_I_frame)
{
	if (!user)
		return -1;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
    if (!p || user->pool == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_destroyLock) {
		return -1;
	}

	if (p->_lasttime2 == 0) {
		return NK_MB_NO_BUFFER;
	}

	unsigned long long curPtsMs = clock_ms();
	unsigned long long _lasttime2 = p->_lasttime2;

	if ((curPtsMs > _lasttime2) && ((curPtsMs - _lasttime2) >= 600000))
	{
		MEDIABUF_DEBUG("lasttime2:%lld ms", (long long)(curPtsMs - p->_lasttime2));
		return NK_MB_INVALID_HANDLE;
	}

	return _ReadBuffer2_ex(user, false, (unsigned char **)ret_data_ptr, ret_data, ret_size, NULL, pts1, pts2, need_I_frame);
}

int NK_MEDIABUFFER_GetReadId(lpMB_USER user)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) user->pool;
	if (!p || user->pool == NK_MB_INVALID_HANDLE) {
		return -1;
	}
	if (p->_destroyLock) {
		return -1;
	}

	return p->_currentReadId[user->userId];
}


static int GetCurrentFPS(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_destroyLock) {
		return -1;
	}
    return p->_fps;
}

static int GetCurrentBitrate(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_destroyLock) {
		return -1;
	}
    return p->_bitrate;
}

bool NK_MEDIABUFFER_is_empty(lpMB_USER user)
{
    PMEDIA_BUFFER pool = NULL;
	if(!user)
		return true;
	pool = (PMEDIA_BUFFER) user->pool;
	unsigned long pHandle = (unsigned long)pool;
	if (!pHandle || pHandle == NK_MB_INVALID_HANDLE) {
	   return true;
	}
	if (pool->_destroyLock) {
	   return true;
	}

	if (pool->_lasttime2 == 0)
	{
		return true;
	}

	unsigned long long curPtsMs = clock_ms();
	unsigned long long _lasttime2 = pool->_lasttime2;
	if ((curPtsMs > _lasttime2) && ((curPtsMs - _lasttime2) >= 3000) &&
		(pool->_readRemindCnt[user->userId] <= _MIN_KEEP_FRAME))
	{
		return true;;
	}

	if (pool->_writeposId == 0 && pool->_writeBigId == 0) {
		return true;
	}else
		return false;
}

int NK_MEDIABUFFER_clear(unsigned long pHandle) /* must call in write thread/user*/
{
	int i;
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return -1;
	}
	if (p->_destroyLock)
		return -1;
	if (p->_writelock)
		return -1;
	user_enter_critical(pHandle);
	AtomicSwap(1,&p->_writelock, p->_writelock);
	// check all readers are done!
	int nread = 0;
	time_t _t1 = time(NULL);
	for(;;) {
		nread = 0;
		for (i = 0; i < p->_max_users; i++) {
			if (p->_readlock[i]) {
				nread++;
			}
		}
		if (nread == 0) break;
		if (abs(time(NULL) - _t1) > 60) {
			break;
		}
	}
	if (nread > 0) {
		AtomicSwap(0,&p->_writelock, p->_writelock);
		user_leave_critical(pHandle);
		return -1;
	}
	mediabuffer_reset(p);

	AtomicSwap(0,&p->_writelock, p->_writelock);
	user_leave_critical(pHandle);
	return 0;
}

int NK_MEDIABUFFER_DisableOverwrite(unsigned long pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return -1;
	}
	p->bOverwriteEnable = 0;

	return 0;
}


unsigned int NK_MEDIABUFFER_getWriteCount(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return NK_MB_INVALID_HANDLE;
    }
	if (p->_destroyLock) {
		return -1;
	}
	return p->_writeposId;
}

int NK_MEDIABUFFER_getCurrentFPS(unsigned long pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return -1;
	}
	if (p->_destroyLock) {
	   return NK_MB_INVALID_HANDLE;
	}

	return GetCurrentFPS(pHandle);
}

int NK_MEDIABUFFER_getCurrentBitrate(unsigned long pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return -1;
	}
	if (p->_destroyLock) {
	   return -1;
	}

	return GetCurrentBitrate(pHandle);
}

int NK_MEDIABUFFER_getUserReadCount(unsigned long pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
	   return -1;
	}
	if (p->_destroyLock) {
	   return -1;
	}

	if(pHandle){
		return GetReadUserCount(pHandle);
	}
	return -1;
}

void NK_MEDIABUFFER_dump(unsigned long pHandle)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return;
    }
	if (p->_destroyLock) {
		return;
	}
	printf("name:%s magic1:%x magic2:%x pbuf:%p size:%u maxUser:%d\r\n", p->_name,
		p->magic1, p->magic2, p->_buf, p->_bufsize, p->_max_users);
	printf("Write lock:%d pos:%u id:%u pts:%llu\r\n", p->_writelock, p->_writepos, p->_writeposId, p->_writingPts);
	printf("KeyInfo Id[%u,%u] Pos[%u,%u] Size[%u,%u] Pts[%llu, %llu]\r\n", p->_keyId[0], p->_keyId[1], p->_keyPos[0], p->_keyPos[1],
		p->_keySize[0], p->_keySize[1], p->_keyPtsUs[0], p->_keyPtsUs[1]);
	printf("MinorKeyInfo Pos[%u,%u]\r\n", p->_MinorKeyPos[0], p->_MinorKeyPos[1]);
	printf("MaxRxDeltaTimeMs=%llu (update @%llu) now=%llu\r\n", p->maxRxDelta, p->maxRxUpdTime, clock_ms());

	int i;
	printf("Read User Info:\r\n");
	for (i=0;i < p->_max_users;i++)
	{
		if (p->_isuse[i])
		{
			printf("User[%d] lock:%d,%d Read Pos:%u,Next:%u Id:%u LastKeyId:%u remind:%u\r\n", i, p->_readlock[i], p->_readlock2[i],
				p->_readpos[i], p->_readposNext[i],
				p->_readposId[i], p->_readLastKeyId[i], p->_readRemindCnt[i]);
			printf("\tVideoCnt=%u Total=%u writeid=%u(vid=%u) readid=%u(vid=%u) readcnt=%u(v=%u) %f\r\n",
					p->_writeposVid - p->_readposVid[i], p->_writeposId - p->_readposId[i],
					p->_writeposId, p->_writeposVid, p->_readposId[i], p->_readposVid[i],
					p->_readcount[i], p->_readVcount[i], (float)p->_readVcount[i]/p->_writeposVid);

		}
		else
			printf("User[%d] not use\r\n", i);
	}
}

int NK_MEDIABUFFER_GetFrameRxStatistics(unsigned long pHandle, int *maxDelta, int *avrageDelta, int *maxLossCounter, int *maxLosTimeMsec)
{
    PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
    if (!p || pHandle == NK_MB_INVALID_HANDLE) {
        return -1;
    }
	if (p->_destroyLock) {
		return -1;
	}

	if (maxDelta) *maxDelta = p->maxRxDelta;
	if (avrageDelta) *avrageDelta = p->uAverageRxDelta;
	if (maxLossCounter) *maxLossCounter = p->uLossFrameCounter;
	if (maxLosTimeMsec) *maxLosTimeMsec = p->uLossPtsCounter/1000;

	return 0;
}

static unsigned int _getReaderFrameCount(lpMB_USER user,  int bVideo, int bAudio)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) NULL;
	PBUFHDR lhdr = NULL;
	int lreadpos = 0;
	unsigned int lastid;
	int counterV = 0;
	int counterA = 0;

	if (user)
	{
		p = (PMEDIA_BUFFER) user->pool;
	}

	if (!p) {
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	if (p->_destroyLock) {
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	/* buffer */
	if (p->_writeposId == 0 && p->_writeBigId == 0)
	{
		//printf("%s:%d nodata\r\n", __FUNCTION__, __LINE__);
		return 0;
	}

	if (p->_readposNext[user->userId] != -1 && p->_overwriteread[user->userId] == 0) {
		lreadpos = p->_readposNext[user->userId];
	} else {
		lreadpos = _ReadBuffer2(user, true, NULL, NULL, NULL, NULL, NULL, NULL);
		if (lreadpos < 0)
		{
			//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
			return -1;
		}
		//printf("couter: overwerite readpos %s:%d %d\r\n", __FUNCTION__, __LINE__, lreadpos);
	}

	if (lreadpos < 0 || lreadpos >= p->_bufsize)
	{
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	//printf("couter: readpos %s:%d %d\r\n", __FUNCTION__, __LINE__, lreadpos);

	lhdr = (PBUFHDR)(p->_buf + lreadpos);
	if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId) {
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	if (lhdr->_buftype == NK_MB_FT_AUDIO) {
		counterA++;
	} else {
		counterV++;
	}

	lastid = lhdr->_id;
	lreadpos = lhdr->_nextpos;

	while (lreadpos >= 0 && lreadpos < p->_bufsize)  {
		lhdr = (PBUFHDR) (p->_buf + lreadpos);

		if (lhdr->_flag != _MB_ENTRY_MAGIC) {
			break;
		}

		if (lhdr->_id <= lastid) {
			break;
		}
		if (lhdr->_id >= p->_writeposId)
		{
			break;
		}

		if (lhdr->_buftype == NK_MB_FT_AUDIO) {
			counterA++;
		} else {
			counterV++;
		}

		if (lhdr->_id == 0) {
			break;
		}
		//printf("id=%d->%d\r\n", lastid, lhdr->_id);

		lreadpos = lhdr->_nextpos;
		lastid = lhdr->_id;
	}

	//printf("VideoCnt=%d AudioCnt=%d Total=%d\r\n", counterV, counterA, counterV + counterA);
	if (bVideo && bAudio) {
		return counterA + counterV;
	} else if (bVideo) {
		return counterV;
	} else {
		return counterA;
	}
}

static unsigned int _getFastGetReaderFrameCount(lpMB_USER user,  int bVideo, int bAudio)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) NULL;
	int counterV = 0;
	int counterA = 0;
	int counter = 0;
	unsigned int writeid = 0;
	unsigned int writeVid = 0;
	unsigned int readId = 0;
	unsigned int readVid = 0;
	int readCount = 0;

	if (user)
	{
		p = (PMEDIA_BUFFER) user->pool;
	}

	if (!p) {
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	if (p->_destroyLock) {
		//printf("%s:%d\r\n", __FUNCTION__, __LINE__);
		return -1;
	}

	/* buffer */
	if (p->_writeposId == 0 && p->_writeBigId == 0)
	{
		//printf("%s:%d nodata\r\n", __FUNCTION__, __LINE__);
		return 0;
	}

	writeVid = p->_writeposVid;
	writeid = p->_writeposId;
	readId = p->_readposId[user->userId];
	readVid = p->_readposVid[user->userId];
	readCount = p->_readcount[user->userId];

	if (writeVid > readVid)
	{
		counterV = writeVid - readVid -1;
	}

	if (readCount == 0)
	{
		counterV++;
	}

	if (writeid > readId)
	{
		counter = writeid - readId -1;
	}
	if (readCount == 0)
	{
		counter++;
	}

	counterA = counter - counterV;


	//printf("MB[%s][%d] VideoCnt=%d AudioCnt=%d Total=%d/%d writeid=%u(vid=%u) readid=%u(vid=%u)\r\n",
	//	p->_name, user->userId, counterV, counterA, counterV + counterA, counter,
	//	writeid, writeVid, readId, readVid);

	if (bVideo && bAudio) {
		return counterA + counterV;
	} else if (bVideo) {
		return counterV;
	} else {
		return counterA;
	}
}


unsigned int NK_MEDIABUFFER_getVideoFrameCount(unsigned long pHandle)
{
	PMEDIA_BUFFER p = (PMEDIA_BUFFER) pHandle;
	if (!p || pHandle == NK_MB_INVALID_HANDLE) {
		return 0;
	}

	if (p->_destroyLock) {
		return 0;
	}

	PBUFHDR lhdr = NULL;
	int lreadpos = 0;
	unsigned int lastid;
	unsigned long long latest_video_pts = 0;
	int counter = 0;

	user_enter_critical(pHandle);

	if (p->_keySize[0] <= 0) {
		user_leave_critical(pHandle);
		return 0;
	}

	lhdr = (PBUFHDR) (p->_buf + p->_lastwritepos);
	if (lhdr->_flag != _MB_ENTRY_MAGIC || lhdr->_id >= p->_writeposId) {
		user_leave_critical(pHandle);
		return 0;
	}

	if (lhdr->_buftype != NK_MB_FT_AUDIO) {
		counter++;
	}

	lastid = lhdr->_id;
	lreadpos = lhdr->_prevpos;

	while (lreadpos >= 0 && lreadpos < p->_bufsize)  {
		lhdr = (PBUFHDR) (p->_buf + lreadpos);

		if (lhdr->_flag != _MB_ENTRY_MAGIC) {
			break;
		}

		if (lhdr->_id >= lastid) {
			break;
		}

		if (lhdr->_buftype != NK_MB_FT_AUDIO) {
			counter++;
		}

		if (lhdr->_id == 0) {
			break;
		}

		lreadpos = lhdr->_prevpos;
		lastid = lhdr->_id;
	}

	user_leave_critical(pHandle);
	return counter;
}


int NK_MEDIABUFFER_SetCmd(lpMB_USER user, unsigned long pHandle, int cmdid, int args1, int args2)
{
    PMEDIA_BUFFER pool = NULL;

	if(user) {
		pool = (PMEDIA_BUFFER) user->pool;
		pHandle = (unsigned long)pool;
	}
	else {
		pool = (PMEDIA_BUFFER) pHandle;
	}
	if (!pHandle || pHandle == (unsigned long)NK_MB_INVALID_HANDLE) {
	   printf("%s:%d\r\n", __FUNCTION__, __LINE__);
	   return -1;
	}

	if (pool->_destroyLock) {
	   printf("%s:%d\r\n", __FUNCTION__, __LINE__);
	   return -1;
	}

	if (cmdid == MEDIABUF_CMD_ENABLE_RX_DELTA_LOG)
	{
		pool->bFrameTimeLogEn = args1;
	}
	else if (cmdid == MEDIABUF_CMD_SET_STAT_RANGE_TIME)
	{
		pool->uDeltaStatRangeTime = args1;
		MEDIABUF_TRACE("MEDIABUF_CMD_SET_STAT_RANGE_TIME=%d", args1);
	}
#if 0
	else if (cmdid == MEDIABUF_CMD_GET_FRAME_CNT)
	{
		return _getReaderFrameCount(user,  true, true);
	}
	else if (cmdid == MEDIABUF_CMD_GET_VIDEO_FRAME_CNT)
	{
		return _getReaderFrameCount(user, true, false);
	}
	else if (cmdid == MEDIABUF_CMD_GET_AUDIO_FRAME_CNT)
	{
		return _getReaderFrameCount(user, false, true);
	}
#else
	else if (cmdid == MEDIABUF_CMD_GET_FRAME_CNT)
	{
		return _getFastGetReaderFrameCount(user,  true, true);
	}
	else if (cmdid == MEDIABUF_CMD_GET_VIDEO_FRAME_CNT)
	{
		return _getFastGetReaderFrameCount(user, true, false);
	}
	else if (cmdid == MEDIABUF_CMD_GET_AUDIO_FRAME_CNT)
	{
		return _getFastGetReaderFrameCount(user, false, true);
	}
#endif
	else {
		return -1;
	}

	return 0;
}



#ifdef __cplusplus
}
#endif
