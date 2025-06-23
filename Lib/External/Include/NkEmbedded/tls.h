#include <stdlib.h>
#include <stdio.h>
#include <NkUtils/types.h>
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/mutex.h>

#if !defined(NK_EMB_TLS_H_)
#define NK_EMB_TLS_H_
NK_CPP_EXTERN_BEGIN

typedef enum
{
	EN_TLS_VER_NOT_SET,
	EN_TLS_VER_NONE,
	EN_TLS_VER_1_0,
	EN_TLS_VER_1_1,
	EN_TLS_VER_1_2,
	EN_TLS_VER_1_3,
	EN_TLS_VER_DEFAULT = EN_TLS_VER_1_2,
}enMIN_TLS_VER;

typedef struct NK_CERT_BUF
{
	//
	NK_Char crt[2048];
	NK_Char key[2048];
	NK_Int crt_len;
	NK_Int key_len;

	//
	NK_PChar ca_path;
}stNK_CERT_BUF, *pstNK_CERT_BUF;

typedef struct NK_TLS_OBJ stNK_TLS_OBJ, pstNK_TLS_OBJ;

typedef struct NK_TLS_CTX
{
#define NK_This struct NK_TLS_CTX *const
	NK_Allocator *Alloctr;
	NK_PVoid tls_ctx;
	NK_Int is_server;///0:client 1:server
	NK_Mutex *mutex;
	NK_Int obj_cnt;
	NK_Boolean is_freed;

	///public:

	///(ses)ctxsessesctx
	stNK_TLS_OBJ *(*newSession)(NK_This, NK_Int client_fd);

	///
	NK_Int (*setParam)(NK_This, stNK_CERT_BUF *cert, enMIN_TLS_VER min_ver);
	///
	//NK_Int (*setMinVer)(NK_This, enMIN_TLS_VER min_ver);///TLS
	//NK_Int (*setCert)(NK_This, stNK_CERT_BUF *cert);///

	NK_Int (*destroy)(NK_This);

#undef NK_This
}stNK_TLS_CTX, *pstNK_TLS_CTX;

struct NK_TLS_OBJ
{
#define NK_This struct NK_TLS_OBJ *const
	NK_Allocator *Alloctr;
	NK_PVoid tls_obj;///mbedtls_ssl_context* or SSL*
	NK_Mutex *mutex;///NK_TLS_CTX::mutex
	stNK_TLS_CTX *ctx;

	///public:

	NK_Int(*handshake)(NK_This);//TLS
	size_t (*write)(NK_This, NK_PChar buf, size_t len);
	size_t (*read)(NK_This, NK_PChar buf, size_t len);
	size_t (*peek)(NK_This, NK_PChar buf, size_t len);
	size_t (*getPeekLen)(NK_This);
	//NK_Int (*close)(NK_This);
	NK_Int (*destroy)(NK_This);

#undef NK_This
};

/**
 * @brief TLS NK_TLS_DestroyCtx  destroy 
 * @note ctxnewSession(ses)ctxsessesctx
 * @param cert ca
 * @param enMinVer TLS EN_TLS_VER_1_2
 * @return NULL
 */
stNK_TLS_CTX *NK_TLS_CreateCtx(NK_Allocator *Alloctr, NK_Boolean is_server, stNK_CERT_BUF *cert, enMIN_TLS_VER enMinVer);

/**
 * @brief TLS newSession 
 * @param ctx 
 * @return 0-1
 */
NK_Int NK_TLS_DestroyCtx(stNK_TLS_CTX *ctx);

NK_CPP_EXTERN_END
#endif /* NK_EMB_TLS_H_ */
