/*
 * TS_Write.c - MPEG-TS writer for TF-card recording
 *
 * NOTE: If SUPPORT_RECORD_ENCRYPTION is enabled, this file writes an encrypted
 * container format (header + AES-256-GCM chunks). It will NOT be playable as a
 * normal .ts file on PC without the matching decryption player.
 */

#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>

#include <malloc.h>
#include <errno.h>
#include <fcntl.h>

#include "libmpeg/mpeg_ps.h"
#include "libmpeg/mpeg_ts.h"
#include "libmpeg/mpeg_ts_proto.h"

#include "libMp4/TS_Write.h"

/* Write buffering size used by original TS writer (also used as encryption chunk size). */
#ifndef TS_WRITE_MAX_LEN
#define TS_WRITE_MAX_LEN (64 * 1024)
#endif

typedef struct tagTSWRITEBUF_
{
    void* pMediaBuf;
    int   nBufSize;
    int   nFileSize;
} stTSWRITEBUF, *pstTSWRITEBUF;

static stTSWRITEBUF g_stWriteBuf = { 0 };

#ifdef SUPPORT_RECORD_ENCRYPTION
#include <wolfssl/options.h>
#include <wolfssl/wolfcrypt/types.h>
#include <wolfssl/wolfcrypt/aes.h>
#include <wolfssl/wolfcrypt/random.h>
#include <wolfssl/wolfcrypt/pwdbased.h>
#include <wolfssl/wolfcrypt/hmac.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include <stddef.h> /* offsetof */

/* ---------- Encryption parameters (camera side) ---------- */
/* Set a real password (or provide via compiler: -DTF_RECORD_PASSWORD="\"pass\"" ) */
#ifndef TF_RECORD_PASSWORD
#define TF_RECORD_PASSWORD "123456"
#endif

#ifndef TF_RECORD_PBKDF2_ITERS
#define TF_RECORD_PBKDF2_ITERS (200000)
#endif

#define TFREC_ENC_VER  (1u)
#define TFREC_KDF_ID_PBKDF2_SHA256 (1u)

/* File format:
 * [Header stTFREC_ENC_HEADER_V1]
 * Repeated for each encrypted chunk:
 *   [u32_le plain_len][ciphertext (plain_len bytes)][tag16]
 */
#pragma pack(push, 1)
typedef struct tagTFREC_ENC_HEADER_V1
{
    uint8_t magic[8];              /* "ARCSENC1" */
    uint8_t version;               /* TFREC_ENC_VER */
    uint8_t kdf_id;                /* TFREC_KDF_ID_PBKDF2_SHA256 */
    uint8_t header_len_le[2];      /* sizeof(header) */
    uint8_t pbkdf2_iters_le[4];    /* TF_RECORD_PBKDF2_ITERS */
    uint8_t chunk_size_le[4];      /* chunk size in bytes */

    uint8_t salt[16];              /* PBKDF2 salt */
    uint8_t wrap_nonce[12];        /* nonce for wrapping DEK_master */
    uint8_t wrap_tag[16];          /* GCM tag for wrapped_dek */
    uint8_t wrapped_dek[32];       /* DEK_master encrypted with KEK */

    uint8_t file_id[16];           /* per-file random, for per-file key derivation */
    uint8_t nonce_base[8];         /* base for per-chunk nonce */
} stTFREC_ENC_HEADER_V1;
#pragma pack(pop)

/* AAD used when wrapping DEK_master (exclude wrap_tag + wrapped_dek which are outputs) */
#define TFREC_WRAP_AAD_LEN ((uint32_t)offsetof(stTFREC_ENC_HEADER_V1, wrap_tag))

typedef struct tagTFREC_ENC_CTX
{
    FILE* fp;
    struct tagTFREC_ENC_CTX* next;

    stTFREC_ENC_HEADER_V1 hdr;

    uint8_t dek_master[32];
    uint8_t dek_file[32];

    uint8_t* plain_buf;
    uint8_t* cipher_buf;
    uint32_t plain_used;
    uint32_t chunk_index;
    uint32_t chunk_size;

    int file_size;
} stTFREC_ENC_CTX;

static stTFREC_ENC_CTX* g_tfrec_enc_list = NULL;

static void tfrec_secure_zero(void* p, size_t n)
{
    volatile uint8_t* v = (volatile uint8_t*)p;
    while (n--) *v++ = 0;
}

static void tfrec_u16_to_le(uint16_t v, uint8_t out[2])
{
    out[0] = (uint8_t)(v & 0xFFu);
    out[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void tfrec_u32_to_le(uint32_t v, uint8_t out[4])
{
    out[0] = (uint8_t)(v & 0xFFu);
    out[1] = (uint8_t)((v >> 8) & 0xFFu);
    out[2] = (uint8_t)((v >> 16) & 0xFFu);
    out[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void tfrec_u32_to_be(uint32_t v, uint8_t out[4])
{
    out[0] = (uint8_t)((v >> 24) & 0xFFu);
    out[1] = (uint8_t)((v >> 16) & 0xFFu);
    out[2] = (uint8_t)((v >> 8) & 0xFFu);
    out[3] = (uint8_t)(v & 0xFFu);
}

static int tfrec_rng_bytes(uint8_t* out, uint32_t len)
{
    WC_RNG rng;
    if (wc_InitRng(&rng) != 0) return 0;
    if (wc_RNG_GenerateBlock(&rng, out, len) != 0) { wc_FreeRng(&rng); return 0; }
    wc_FreeRng(&rng);
    return 1;
}

static int tfrec_kdf_pbkdf2_sha256(const char* password,
                                   const uint8_t salt[16],
                                   int iters,
                                   uint8_t out_kek[32])
{
    int pass_len = (int)strlen(password);
    int ret = wc_PBKDF2(out_kek,
                        (const uint8_t*)password, pass_len,
                        salt, 16,
                        iters,
                        32,
                        WC_SHA256);
    return (ret == 0);
}

/* HKDF may not be enabled; use HMAC-SHA256(dek_master, file_id) for per-file key derivation */
static int tfrec_derive_dek_file(const uint8_t dek_master[32],
                                 const uint8_t file_id[16],
                                 uint8_t out_dek_file[32])
{
    Hmac h;
    int ret = wc_HmacSetKey(&h, WC_SHA256, dek_master, 32);
    if (ret != 0) return 0;
    ret = wc_HmacUpdate(&h, file_id, 16);
    if (ret != 0) return 0;
    ret = wc_HmacFinal(&h, out_dek_file);
    return (ret == 0);
}

static int tfrec_aes_256_gcm_encrypt(const uint8_t key[32],
                                     const uint8_t nonce[12],
                                     const uint8_t* aad, uint32_t aad_len,
                                     const uint8_t* pt,  uint32_t pt_len,
                                     uint8_t* ct,
                                     uint8_t tag[16])
{
    Aes aes;
    if (wc_AesGcmSetKey(&aes, key, 32) != 0) return 0;
    if (wc_AesGcmEncrypt(&aes, ct, pt, pt_len, nonce, 12, tag, 16, aad, aad_len) != 0) return 0;
    return 1;
}

static stTFREC_ENC_CTX* tfrec_ctx_find(FILE* fp)
{
    stTFREC_ENC_CTX* cur = g_tfrec_enc_list;
    while (cur)
    {
        if (cur->fp == fp) return cur;
        cur = cur->next;
    }
    return NULL;
}

static void tfrec_ctx_add(stTFREC_ENC_CTX* ctx)
{
    ctx->next = g_tfrec_enc_list;
    g_tfrec_enc_list = ctx;
}

static void tfrec_ctx_remove(FILE* fp)
{
    stTFREC_ENC_CTX* prev = NULL;
    stTFREC_ENC_CTX* cur = g_tfrec_enc_list;

    while (cur)
    {
        if (cur->fp == fp)
        {
            if (prev) prev->next = cur->next;
            else g_tfrec_enc_list = cur->next;

            if (cur->plain_buf) free(cur->plain_buf);
            if (cur->cipher_buf) free(cur->cipher_buf);

            tfrec_secure_zero(cur->dek_master, sizeof(cur->dek_master));
            tfrec_secure_zero(cur->dek_file, sizeof(cur->dek_file));
            tfrec_secure_zero(&cur->hdr, sizeof(cur->hdr));

            free(cur);
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

static int tfrec_write_chunk(stTFREC_ENC_CTX* ctx, const uint8_t* pt, uint32_t pt_len)
{
    uint8_t nonce[12];
    uint8_t tag[16];
    uint8_t len_le[4];

    /* nonce = nonce_base(8) || chunk_index_be(4) */
    memcpy(nonce, ctx->hdr.nonce_base, 8);
    tfrec_u32_to_be(ctx->chunk_index, nonce + 8);

    tfrec_u32_to_le(pt_len, len_le);

    if (!tfrec_aes_256_gcm_encrypt(ctx->dek_file, nonce,
                                  (const uint8_t*)&ctx->hdr, (uint32_t)sizeof(ctx->hdr),
                                  pt, pt_len,
                                  ctx->cipher_buf,
                                  tag))
    {
        return 0;
    }

    if (fwrite(len_le, 1, 4, ctx->fp) != 4) return 0;
    if (pt_len > 0 && fwrite(ctx->cipher_buf, 1, pt_len, ctx->fp) != pt_len) return 0;
    if (fwrite(tag, 1, 16, ctx->fp) != 16) return 0;

    fsync(fileno(ctx->fp));
    ctx->file_size += 4 + (int)pt_len + 16;
    posix_fadvise(fileno(ctx->fp), 0, ctx->file_size, POSIX_FADV_DONTNEED);

    ctx->chunk_index++;
    return 1;
}

/* Initialize encryption for a newly opened file (writes header immediately). */
static int tfrec_enc_init_for_file(FILE* fp, uint32_t chunk_size)
{
    if (fp == NULL) return 0;
    if (tfrec_ctx_find(fp) != NULL) return 1;

    stTFREC_ENC_CTX* ctx = (stTFREC_ENC_CTX*)calloc(1, sizeof(stTFREC_ENC_CTX));
    if (!ctx) return 0;

    ctx->fp = fp;
    ctx->chunk_size = (chunk_size == 0) ? (uint32_t)TS_WRITE_MAX_LEN : chunk_size;

    ctx->plain_buf  = (uint8_t*)malloc(ctx->chunk_size);
    ctx->cipher_buf = (uint8_t*)malloc(ctx->chunk_size);
    if (!ctx->plain_buf || !ctx->cipher_buf)
    {
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }

    /* Build header (fields that are used as AAD must be set before wrapping). */
    memcpy(ctx->hdr.magic, "ARCSENC1", 8);
    ctx->hdr.version = (uint8_t)TFREC_ENC_VER;
    ctx->hdr.kdf_id  = (uint8_t)TFREC_KDF_ID_PBKDF2_SHA256;
    tfrec_u16_to_le((uint16_t)sizeof(ctx->hdr), ctx->hdr.header_len_le);
    tfrec_u32_to_le((uint32_t)TF_RECORD_PBKDF2_ITERS, ctx->hdr.pbkdf2_iters_le);
    tfrec_u32_to_le((uint32_t)ctx->chunk_size, ctx->hdr.chunk_size_le);

    /* Randomize salts/nonces/ids + master key */
    if (!tfrec_rng_bytes(ctx->hdr.salt, 16) ||
        !tfrec_rng_bytes(ctx->hdr.wrap_nonce, 12) ||
        !tfrec_rng_bytes(ctx->hdr.file_id, 16) ||
        !tfrec_rng_bytes(ctx->hdr.nonce_base, 8) ||
        !tfrec_rng_bytes(ctx->dek_master, 32))
    {
        tfrec_ctx_remove(fp); /* safe even if not in list yet */
        /* manually free */
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }

    /* Derive KEK and wrap DEK_master into header.wrapped_dek */
    uint8_t kek[32];
    if (!tfrec_kdf_pbkdf2_sha256(TF_RECORD_PASSWORD, ctx->hdr.salt, (int)TF_RECORD_PBKDF2_ITERS, kek))
    {
        tfrec_secure_zero(kek, sizeof(kek));
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }

    uint8_t wrap_tag[16];
    uint8_t wrap_ct[32];
    if (!tfrec_aes_256_gcm_encrypt(kek, ctx->hdr.wrap_nonce,
                                  (const uint8_t*)&ctx->hdr, TFREC_WRAP_AAD_LEN,
                                  ctx->dek_master, 32,
                                  wrap_ct,
                                  wrap_tag))
    {
        tfrec_secure_zero(kek, sizeof(kek));
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }
    tfrec_secure_zero(kek, sizeof(kek));

    memcpy(ctx->hdr.wrapped_dek, wrap_ct, 32);
    memcpy(ctx->hdr.wrap_tag, wrap_tag, 16);

    /* Derive per-file data key */
    if (!tfrec_derive_dek_file(ctx->dek_master, ctx->hdr.file_id, ctx->dek_file))
    {
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }

    /* Write header */
    if (fwrite(&ctx->hdr, 1, sizeof(ctx->hdr), fp) != sizeof(ctx->hdr))
    {
        if (ctx->plain_buf) free(ctx->plain_buf);
        if (ctx->cipher_buf) free(ctx->cipher_buf);
        free(ctx);
        return 0;
    }

    ctx->file_size = (int)sizeof(ctx->hdr);
    ctx->plain_used = 0;
    ctx->chunk_index = 0;

    tfrec_ctx_add(ctx);
    return 1;
}

/* Finalize: encrypt remaining plaintext (if any) and remove ctx */
static void tfrec_enc_finalize_for_file(FILE* fp)
{
    stTFREC_ENC_CTX* ctx = tfrec_ctx_find(fp);
    if (!ctx) return;

    if (ctx->plain_used > 0)
    {
        (void)tfrec_write_chunk(ctx, ctx->plain_buf, ctx->plain_used);
        ctx->plain_used = 0;
    }

    tfrec_ctx_remove(fp);
}
#endif /* SUPPORT_RECORD_ENCRYPTION */

static void* ts_alloc(void* param, size_t bytes)
{
	static char s_buffer[188];
	assert(bytes <= sizeof(s_buffer));
	return s_buffer;
}

static void ts_free(void* param, void* packet)
{
	return;
}

static void ts_write(void* param, void* data, size_t bytes)
{
#ifdef SUPPORT_RECORD_ENCRYPTION
    /* If encryption context exists for this FILE*, write encrypted container format instead of plain TS. */
    FILE* fp = (FILE*)param;
    stTFREC_ENC_CTX* ctx = tfrec_ctx_find(fp);
    if (ctx != NULL)
    {
        const uint8_t* src = (const uint8_t*)data;
        uint32_t left = (uint32_t)bytes;

        while (left > 0)
        {
            uint32_t space = ctx->chunk_size - ctx->plain_used;
            uint32_t take  = (left < space) ? left : space;

            memcpy(ctx->plain_buf + ctx->plain_used, src, take);
            ctx->plain_used += take;

            src  += take;
            left -= take;

            if (ctx->plain_used == ctx->chunk_size)
            {
                (void)tfrec_write_chunk(ctx, ctx->plain_buf, ctx->chunk_size);
                ctx->plain_used = 0;
            }
        }
        return;
    }
#endif

    /* Plain TS write (original behavior) */
    if (NULL != g_stWriteBuf.pMediaBuf)
    {
        if ((g_stWriteBuf.nBufSize + (int)bytes) > TS_WRITE_MAX_LEN)
        {
            fwrite(g_stWriteBuf.pMediaBuf, g_stWriteBuf.nBufSize, 1, (FILE*)param);
            fwrite(data, bytes, 1, (FILE*)param);
            fsync(fileno((FILE*)param));
            posix_fadvise(fileno((FILE*)param), 0, g_stWriteBuf.nFileSize, POSIX_FADV_DONTNEED);
            g_stWriteBuf.nFileSize += g_stWriteBuf.nBufSize + (int)bytes;
            memset(g_stWriteBuf.pMediaBuf, 0, TS_WRITE_MAX_LEN);
            g_stWriteBuf.nBufSize = 0;
        }
        else
        {
            memcpy((uint8_t*)g_stWriteBuf.pMediaBuf + g_stWriteBuf.nBufSize, data, bytes);
            g_stWriteBuf.nBufSize += (int)bytes;
        }
    }
    else
    {
        fwrite(data, bytes, 1, (FILE*)param);
        fsync(fileno((FILE*)param));
        posix_fadvise(fileno((FILE*)param), 0, g_stWriteBuf.nFileSize, POSIX_FADV_DONTNEED);
        g_stWriteBuf.nFileSize += (int)bytes;
    }
}



inline const char* ts_type(int type)
{
	printf("PSI_STREAM_AAC \n");
	switch (type)
	{
		case PSI_STREAM_MP3: return "MP3";
		case PSI_STREAM_AAC: return "AAC";
		case PSI_STREAM_H264: return "H264";
		case PSI_STREAM_H265: return "H265";
		default: return "*";
	}
}

typedef struct tagTSWRITE{
	FILE* pFile;
	void* hMpegts;
	int	  nAudioId;
	int	  nVideoId;
}stTSWRITE, *pstTSWRITE;


HTSWRITE TSWRITE_Open(char* pstrFileName, enTSENCTYPE nVencType)
{
	FILE* pFile = NULL;
	if(NULL == pstrFileName)
	{
		return NULL;
	}
	if(NULL == (pFile = fopen(pstrFileName, "wb")))
	{
		printf("ts_write open[%s] err[%s]\n", pstrFileName, strerror(errno));
		return NULL;
	}
	
	if(NULL == g_stWriteBuf.pMediaBuf)
	{
	
		g_stWriteBuf.pMediaBuf = (void*)malloc(TS_WRITE_MAX_LEN);
		if(NULL != g_stWriteBuf.pMediaBuf )
		{		
			g_stWriteBuf.nBufSize = 0;
			g_stWriteBuf.nFileSize = 0;
			memset(g_stWriteBuf.pMediaBuf,0,TS_WRITE_MAX_LEN);	
		}
	}

	pstTSWRITE pTsWrite = (pstTSWRITE)malloc(sizeof(stTSWRITE));
	if(NULL == pTsWrite)
	{
		goto  ERROR;
	}
	memset(pTsWrite, 0 , sizeof(stTSWRITE));

	struct mpeg_ts_func_t tshandler;
	tshandler.alloc = ts_alloc;
	tshandler.write = ts_write;
	tshandler.free = ts_free;
	pTsWrite->pFile = pFile;

#ifdef SUPPORT_RECORD_ENCRYPTION
    /* Initialize file encryption header + keys (writes header immediately). */
    if (!tfrec_enc_init_for_file(pFile, (uint32_t)TS_WRITE_MAX_LEN))
    {
        printf("tfrec_enc_init_for_file failed!\n");
        goto ERROR;
    }
#endif


	printf("tw_write open[%s] ok! \n", pstrFileName);
#ifdef SUPPORT_INDIA_PROJECT
	pTsWrite->hMpegts = mpeg_ts_createEx(&tshandler, pTsWrite->pFile, 1);
#else
	pTsWrite->hMpegts = mpeg_ts_create(&tshandler, pTsWrite->pFile);
#endif
	if(NULL == pTsWrite->hMpegts)
	{
		goto ERROR;
	}
	pTsWrite->nAudioId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_AUDIO_AAC, NULL, 0);
	if(EN_MPEG_TS_H265 == nVencType)
	{
		pTsWrite->nVideoId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_VIDEO_H265, NULL, 0);
	}
	else if(EN_MPEG_TS_H264 == nVencType)
	{
		pTsWrite->nVideoId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_VIDEO_H264, NULL, 0);
	}

	return (HTSWRITE)pTsWrite;

ERROR:

	if(NULL != pFile)
	{
		fclose(pFile);
		printf("tw_write close ok!\n");
	}
	if(NULL != pTsWrite)
	{
		if(NULL != pTsWrite->hMpegts)
		{
			mpeg_ts_destroy(pTsWrite->hMpegts);
		}
		free(pTsWrite);
	}
	return NULL;
}

int TSWRITE_SetDescrip(HTSWRITE hRecord,int nPicWSize, int nPicHSize, int nBitRate, int nFrameRate)
{
	return 0;
}

int TSWRITE_Close(HTSWRITE hRecord)
{
	int nFileSize = 0;
	pstTSWRITE pTsWrite = (pstTSWRITE)hRecord;
	if(NULL == pTsWrite)
	{
		return -1;
	}
	
	if(NULL != pTsWrite->hMpegts)
	{
		mpeg_ts_destroy(pTsWrite->hMpegts);
	}

	#ifndef SUPPORT_RECORD_ENCRYPTION
if(NULL != g_stWriteBuf.pMediaBuf)
	{
		nFileSize = g_stWriteBuf.nFileSize;
		fwrite(g_stWriteBuf.pMediaBuf, g_stWriteBuf.nBufSize, 1, pTsWrite->pFile);
		memset(g_stWriteBuf.pMediaBuf, 0, TS_WRITE_MAX_LEN);
		g_stWriteBuf.nBufSize = 0;
		g_stWriteBuf.nFileSize = 0;	
	}
#endif
	if(NULL != pTsWrite->pFile)
	{
#ifdef SUPPORT_RECORD_ENCRYPTION
        /* Encrypt and write last partial chunk, then free per-file keys/state. */
        tfrec_enc_finalize_for_file(pTsWrite->pFile);
#endif

		//fflush(pTsWrite->pFile);
		//fsync(fileno(pTsWrite->pFile));
		//fdatasync(fileno(pTsWrite->pFile));

		fsync(fileno(pTsWrite->pFile));
		posix_fadvise(fileno(pTsWrite->pFile),0,nFileSize,POSIX_FADV_DONTNEED);
		fclose(pTsWrite->pFile);
		pTsWrite->pFile = NULL;
		printf("tw_write close ok!\n");
	}
	free(pTsWrite);
	//pTsWrite = NULL;
	return 0;
}

int TSWRITE_Write_Ex(HTSWRITE hRecord, enTSENCTYPE nFrameType, unsigned char* pFrameBuf, int nFrameSize, uint64_t TimeStamp, enTSSLICETYPE nSliceType, lpTFSDK_PMT_FRAMEINFO pstPmtInfo)
{
	int nRet = 0;
	int stream_pid = 0;
	pstTSWRITE pstWrite = (pstTSWRITE)hRecord;
	if(NULL == pstWrite || NULL == pFrameBuf || 0 == nFrameSize)
	{
		return EN_TSWRITE_ERR_FAILT;
	}

	int flags = (EN_SLICE_TYPE_I == nSliceType) ? 1 : 0;
	int64_t pts = TimeStamp * 90;
	int64_t dts = TimeStamp * 90;

	switch(nFrameType)
	{
		case EN_MPEG_TS_H264:
		case EN_MPEG_TS_H265:
			{
				if (0 > mpeg_ts_writeEx(pstWrite->hMpegts, pstWrite->nVideoId, flags, pts, dts, pFrameBuf, (size_t)nFrameSize,
					EN_MPEG_TS_H264 == nFrameType ? PSI_STREAM_H264 : PSI_STREAM_H265, pstPmtInfo, sizeof(stTFSDK_PMT_FRAMEINFO), NK_Nil, 0))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		case EN_MPEG_TS_AAC:
			{
				if (0 > mpeg_ts_writeEx(pstWrite->hMpegts, pstWrite->nAudioId, flags, pts, dts, pFrameBuf, (size_t)nFrameSize,
					PSI_STREAM_AAC, pstPmtInfo, sizeof(stTFSDK_PMT_FRAMEINFO), NK_Nil, 0))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		default:
			return EN_TSWRITE_ERR_TYPE;
	}

	return EN_TSWRITE_ERR_SUCCESS;
}

int TSWRITE_Write(HTSWRITE hRecord, enTSENCTYPE nFrameType, unsigned char* pFrameBuf,	int nFrameSize,	uint64_t TimeStamp, enTSSLICETYPE nSliceType)
{
	int nRet = 0;
	int stream_pid = 0;
	pstTSWRITE pstWrite = (pstTSWRITE)hRecord;
	if(NULL == pstWrite || NULL == pFrameBuf || 0 == nFrameSize)
	{
		return EN_TSWRITE_ERR_FAILT;
	}

	int flags = (EN_SLICE_TYPE_I == nSliceType) ? 1 : 0;
	int64_t pts = TimeStamp *90;
	int64_t dts = TimeStamp *90;

	switch(nFrameType)
	{
		case EN_MPEG_TS_H264:
		case EN_MPEG_TS_H265:
			{
			    if( 0 > mpeg_ts_write(pstWrite->hMpegts, pstWrite->nVideoId,
						flags, pts, dts, pFrameBuf, (size_t)nFrameSize))
			    {
			    	return EN_TSWRITE_ERR_FAILT;
			    }
			}
			break;
		case EN_MPEG_TS_AAC:
			{
				if( 0 > mpeg_ts_write(pstWrite->hMpegts, pstWrite->nAudioId,
						flags, pts, dts, pFrameBuf, (size_t)nFrameSize))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		default:
			return EN_TSWRITE_ERR_TYPE;
	}

	return EN_TSWRITE_ERR_SUCCESS;
}
