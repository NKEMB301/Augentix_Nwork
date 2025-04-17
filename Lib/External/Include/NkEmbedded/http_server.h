/**
 * @brief
 *  HTTP 
 *
 * @details
 *   NK_Log::setModLevel  HTTPServer 
 *
 */


#include <NkUtils/types.h>
#include <NkUtils/allocator.h>
#include <NkUtils/macro.h>
#include <NkUtils/http_utils.h>
#include <NkEmbedded/thread.h>
#include <NkEmbedded/socket.h>
#include <NkEmbedded/spook2.h>


#if !defined(NK_HTTP_SERVER_H_)
#define NK_HTTP_SERVER_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  Keep-Alive 
 */
#define NK_HTTP_SERVER_DEF_KEEP_ALIVE (15)

/**
 * @brief
 *  
 */
#define NK_HTTP_SERVER_MAX_USER_NAME_SZ (32)

/**
 * @brief
 *  
 */
#define NK_HTTP_SERVER_MAX_USER_PASSPHRASE_SZ (NK_HTTP_SERVER_MAX_USER_NAME_SZ)

/**
 * @brief
 *   realm 
 */
#define NK_HTTP_SERVER_MAX_REALM_SZ (32)

/**
 * @brief
 *  
 */
#define NK_HTTP_SERVER_MAX_NONCE_SZ (64)

/**
 * @macro
 *  
 */
#define NK_HTTP_SERVER_MAX_CONNECTION (32U)


/**
 * @brief
 *  
 */
#define NK_HTTP_HEAD_FIELD_SZ (1024 * 4)

/**
 * @brief
 *  
 */
#define NK_HTTP_SERVER_NAME "nginx"


/**
 * @brief
 *  
 */
#define NK_HTTP_ACCESS_AUTH_NONE         (0) ///< 
#define NK_HTTP_ACCESS_AUTH_BASIC        (1<<0) ///< 
#define NK_HTTP_ACCESS_AUTH_DIGEST       (1<<1) ///<  MD5
#define NK_HTTP_ACCESS_AUTH_DIGEST_BASIC (NK_HTTP_ACCESS_AUTH_BASIC | NK_HTTP_ACCESS_AUTH_DIGEST) ///< 
#define NK_HTTP_ACCESS_AUTH_DIGEST_MD5   (NK_HTTP_ACCESS_AUTH_DIGEST)
typedef NK_Size Nk_HTTPAccessAuth;


/**
 * @brief
 *  
 */
#define NK_HTTP_METHOD_GET                (1<<1)
#define NK_HTTP_METHOD_PUT                (1<<2)
#define NK_HTTP_METHOD_POST               (1<<3)
#define NK_HTTP_METHOD_PATCH              (1<<4)
#define NK_HTTP_METHOD_DELETE             (1<<5)
#define NK_HTTP_METHOD_COPY               (1<<6)
#define NK_HTTP_METHOD_HEAD               (1<<7)
#define NK_HTTP_METHOD_OPTIONS            (1<<8)
#define NK_HTTP_METHOD_LINK               (1<<9)
#define NK_HTTP_METHOD_UNLINK             (1<<10)
#define NK_HTTP_METHOD_PURGE              (1<<11)
#define NK_HTTP_METHOD_LOCK               (1<<12)
#define NK_HTTP_METHOD_UNLOCK             (1<<13)
#define NK_HTTP_METHOD_PROPFIND           (1<<14)
#define NK_HTTP_METHOD_VIEW               (1<<15)


/**
 * @brief
 *  HTTP 
 */
typedef struct Nk_HTTPAccessUsers {
#define NK_This struct Nk_HTTPAccessUsers *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param username [in]
	 *   @ref NK_HTTP_SERVER_MAX_USER_NAME_SZ 
	 * @param passphrase [in]
	 *   @ref NK_HTTP_SERVER_MAX_USER_PASSPHRASE_SZ 
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*addUser)(NK_This, const NK_Char username[], const NK_Char passphrase[]);

	/**
	 * @brief
	 *  
	 * @details
	 *   NK_HTTPAccessUsers::addUser 
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param username [in]
	 *   @ref NK_HTTP_SERVER_MAX_USER_NAME_SZ 
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*dropUser)(NK_This, NK_Char username[]);

	/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param username [in]
	 *   @ref NK_HTTP_SERVER_MAX_USER_NAME_SZ 
	 * @param passphrase [out]
	 *  
	 *
	 * @return
	 *   NK_True NK_False
	 */
	NK_Boolean
	(*hasUser)(NK_This, NK_Char username[], NK_Char passphrase[]);

	/**
	 * @brief
	 * @details
	 *   url
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param accessable [in]
	 *  
	 * @param username [in]
	 *   Basic \n
	 *   HTTP  Authorization  Basic  base64 
	 * @param realm [in]
	 *  
	 * @param nonce [in]
	 *  
	 * @param response [in]
	 *  
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*challenge)(NK_This, Nk_HTTPAccessAuth access, NK_PChar method, NK_PChar realm, NK_PChar nonce, NK_PChar uri, NK_PChar authorization);


	/**
	 * @brief
	 *   @ref NK_HTTPAccessUsers::challenge() 
	 * @details
	 *   url
	 */
	NK_Boolean
	(*challengeV2)(NK_This, NK_PChar method, NK_PChar realm, NK_PChar nonce, NK_PChar authorization);


	/**
	 * @brief
	 *  
	 *
	 * @return
	 *  
	 */
	NK_Size
	(*number)(NK_This);

	/**
	 * @brief
	 *  
	 * @return
	 */
	NK_Boolean
	(*foreach)(NK_This, NK_Int id, NK_PChar *username, NK_PChar *passphrase);


#undef NK_This
} NK_HTTPAccessUsers;


/**
 * @brief
 *  
 *
 * @param Alloctr [in]
 *
 * @return
 *   Nil
 */
NK_API NK_HTTPAccessUsers *
NK_HTTPServer_CreateAccessUsers(NK_Allocator *Alloctr);

/**
 * @brief
 *  
 *
 * @param HTTPAccessUsers_r [in]
 *  
 *
 * @return
 */
NK_API NK_Int
NK_HTTPServer_FreeAccessUsers(NK_HTTPAccessUsers **HTTPAccessUsers_r);


/**
 * @brief
 *  HTTP 
 */
typedef struct Nk_HTTPServerConfiguration {

	/**
	 * 0 \n
	 *  0
	 *
	 */
	NK_Size maxAttachedCache;

	/**
	 *  False
	 */
	NK_Boolean rcWritable;

	/**
	 *  Keep-Alive 
	 */
	NK_Boolean useKeepAlive;

	/**
	 * Keep-Alive \n
	 *  @ref NK_HTTPServerConfiguration::useKeepAlive  NK_True \n
	 *  @ref NK_HTTP_SERVER_DEF_KEEP_ALIVE 
	 */
	NK_Size maxKeepAlive;

} NK_HTTPServerConfiguration;


/**
 * @brief
 *  HTTP 
 * @details
 *
 */
typedef struct Nk_HTTPServerSession {

	/**
	 * 
	 */
	NK_Allocator *Alloctr;

	/**
	 * Keep-Alive 
	 */
	NK_Size keepalive;

	/**
	 * 
	 */
	NK_Char realm[NK_HTTP_SERVER_MAX_REALM_SZ+1], nonce[NK_HTTP_SERVER_MAX_NONCE_SZ+1];

	/**
	 *  HTTP 
	 */
	Nk_HTTPAccessAuth accessable;

	/**
	 *  HTTP 
	 */
	NK_HTTPAccessUsers *AccessUsers;

	struct {

		/**
		 * 
		 */
		NK_Char headfield[NK_HTTP_HEAD_FIELD_SZ];

		/**
		 * 
		 */
		NK_Size headfieldlen;

		/**
		 * 
		 */
		NK_HTTPHeadField *HeadField;

		/**
		 * 
		 */
		struct {

			/**
			 * 
			 */
			NK_Size len;

			/**
			 *  Nil\n
			 *  HTTP  PUT  POST \n
			 *  @ref NK_HTTPServerConfiguration::maxAttachedCache \n
			 * @ref Alloctr  @ref Alloctr \n
			 * @ref data 
			 */
			NK_PByte data;


		} Content;

	} Request;

	struct {

		/**
		 * 
		 */
		NK_HTTPHeadField *HeadField;

		/**
		 * 
		 */
		struct {

			/**
			 * \n
			 * @ref NK_HTTP_RESP_PUT_DATA() 
			 */
			NK_PByte data;

			/**
			 * 
			 * @ref NK_HTTP_RESP_PUT_DATA_REF() 
			 */
			NK_PByte dataRef;

			/**
			 * \n
			 */
			NK_Size len, max;

			/**
			 * \n
			 * @ref NK_HTTP_RESP_PUT_FILE() 
			 */
			NK_Char filepath[256];

		} Content;

		/**
		 * OPTIONS 
		 */
		NK_UInt32 optionsAllow;

	} Response;

} NK_HTTPServerSession;


/**
 * @macro
 *  
 */
#define NK_HTTP_METHOD_MATCH(__Session, __method)  NK_STRCASEEQ((__Session)->Request.HeadField->method, (__method))
#define NK_HTTP_METHOD_IS_OPTIONS(__Session)       NK_HTTP_METHOD_MATCH(__Session, "OPTIONS")
#define NK_HTTP_METHOD_IS_GET(__Session)           NK_HTTP_METHOD_MATCH(__Session, "GET")
#define NK_HTTP_METHOD_IS_PUT(__Session)           NK_HTTP_METHOD_MATCH(__Session, "PUT")
#define NK_HTTP_METHOD_IS_POST(__Session)          NK_HTTP_METHOD_MATCH(__Session, "POST")


/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutStatus(NK_HTTPServerSession *Session, NK_Int status);

/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutHeadfield(NK_HTTPServerSession *Session, NK_PChar opt, NK_PChar fmt, ...);

/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutBinary(NK_HTTPServerSession *Session, NK_PByte data, NK_Size datalen);

/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_AppendBinary(NK_HTTPServerSession *Session, NK_PByte data, NK_Size datalen);


/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutString(NK_HTTPServerSession *Session, NK_PChar str);

/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_AppendString(NK_HTTPServerSession *Session, NK_PChar str);


/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response \n
 *  
 */
NK_API NK_Void
NK_HTTP_Session_PutFile(NK_HTTPServerSession *Session, NK_PChar path);



/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutRefBinary(NK_HTTPServerSession *Session, NK_PByte data, NK_Size datalen);

/**
 * @brief
 *  
 *
 * @details
 *   CGI  @ref Session->Response 
 */
NK_API NK_Void
NK_HTTP_Session_PutRefString(NK_HTTPServerSession *Session, NK_PChar str);


/**
 * @brief
 *  
 *
 * @details
 *   CGI  OPTIONS 
 *
 * @param Session [in,out]
 *  HTTP 
 * @param options [in]
 *   @ref NK_HTTP_METHOD_* 
 */
NK_API NK_Void
NK_HTTP_Session_OptionsAllow(NK_HTTPServerSession *Session, NK_UInt32 options);

/**
 * @macro
 *  
 */
#define NK_HTTP_RESP_SET_STATUS     NK_HTTP_Session_PutStatus
#define NK_HTTP_RESP_SET_HEAD       NK_HTTP_Session_PutHeadfield
#define NK_HTTP_RESP_PUT_DATA       NK_HTTP_Session_PutBinary
#define NK_HTTP_RESP_ADD_DATA       NK_HTTP_Session_AppendBinary
#define NK_HTTP_RESP_PUT_TEXT       NK_HTTP_Session_PutString
#define NK_HTTP_RESP_ADD_TEXT       NK_HTTP_Session_AppendString
#define NK_HTTP_RESP_PUT_FILE       NK_HTTP_Session_PutFile
#define NK_HTTP_RESP_PUT_DATA_REF   NK_HTTP_Session_PutRefBinary
#define NK_HTTP_RESP_ADD_TEXT_REF   NK_HTTP_Session_PutRefString
#define NK_HTTP_RESP_OPTIONS_ALLOW  NK_HTTP_Session_OptionsAllow


/**
 * @brief
 *  
 * @brief
 *   @ref __Session  HTTP  WWW-Authenticate \n
 *   200 401 WWW-Authenticate 
 *
 * @param __Session [in,out]
 *  
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_HTTPServer_Authorize(NK_HTTPServerSession *Session);

/**
 * @brief
 *  CGI 
 * @details
 *   CGI 
 *
 * @param ctx [in,out]
 *   @ref NK_HTTPServer::addCGI()  @ref NK_HTTPServer::addCGIPrefix() 
 * @param Thread [in]
 *  
 * @param ConnTCP [in]
 *   TCP 
 * @param Session [in,out]
 *  HTTP  HTTP \n
 *   @ref NK_HTTP_*() 
 *
 *
 */
typedef NK_Void (*NK_HTTPServerOnCGI)(NK_PVoid ctx, NK_Thread *Thread, NK_SockTCP *ConnTCP, NK_HTTPServerSession *Session);


/**
 * @brief
 *  
 * @details
 *   HTTP  fopen/fclose/fread \n
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_HTTPServer::addCGI()  @ref NK_HTTPServer::addCGIPrefix() 
 * @param path
 *   URI 
 * @param data [out]
 *  
 * @param datalen [out]
 *  
 * @param gzip [out]
 *   gzip 
 *
 */
typedef NK_Void (*NK_HTTPServerOnNoFileSystemFileHandle)(NK_PVoid ctx, NK_PChar path, NK_PByte *data, NK_Size *datalen, NK_Boolean *gzip);


/**
 * @brief
 *  HTTPServer 
 * @details
 *   HTTPServer 
 *
 */
#pragma pack(push, 4)
typedef struct Nk_HTTPServer {
#define NK_This struct Nk_HTTPServer *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param dir
	 * @return
	 */
	NK_Int
	(*setRealm)(NK_This, NK_PChar realm, NK_PChar nonce);

	/**
	 * @brief
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param realm
	 * @param nonce
	 * @return
	 */
	NK_Int
	(*getRealm)(NK_This, NK_PChar realm, NK_PChar nonce);


	/**
	 * @brief
	 *  
	 *
	 * @details
	 *   www\n
	 *  \n
	 *   @ref path  NK_Nil\n
	 *   404 
	 *
	 * @param path [in]
	 *  
	 * @param accessable [in]
	 *  
	 * @param AccessUsers [in]
	 *  
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*setRcPath)(NK_This, NK_PChar path, Nk_HTTPAccessAuth accessable, NK_HTTPAccessUsers *AccessUsers);

	/**
	 * @brief
	 *  
	 *
	 * @details
	 *   @ref NK_HTTPServer::setRcPath() \n
	 *  
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*getRcPath)(NK_This, NK_PChar stack, NK_Size stacklen);


	/**
	 * @brief
	 *   CGI 
	 * @details
	 *   @ref uri  CGI \n
	 *   @ref access  @ref Users \n
	 *   CGI  @ref access  @ref Users \n
	 *   Unauthoried  @ref OnCGI \n
	 *   Unauthoried  @ref NK_HTTP_ACCESS_AUTH_NONE \n
	 *   @ref OnCGI  @ref NK_HTTPServer_Authorize() \n
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param uri [in]
	 *   CGI  uri uri  CGI 
	 * @param access [in]
	 *   CGI 
	 * @param Users [in]
	 *   CGI 
	 * @param OnEventLoop [in]
	 *  
	 * @param ctx [in,out]
	 *   CGI 
	 *
	 * @see Nk_HTTPAccessAuth
	 * @see NK_HTTPAccessUsers
	 * @see NK_HTTPServerOnCGI
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*addCGI)(NK_This, NK_PChar uri, Nk_HTTPAccessAuth access, NK_HTTPAccessUsers *Users, NK_HTTPServerOnCGI OnEventLoop, NK_PVoid ctx);

	/**
	 * @brief
	 *   CGI 
	 *
	 * param NK_This [in]
	 *  this 
	 * @param uri
	 * @return
	 */
	NK_Int
	(*dropCGI)(NK_This, NK_PChar uri);

	/**
	 * @brief
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param port
	 * @param backlog [in]
	 *   @ref NK_HTTP_SERVER_MAX_CONNECTION \n
	 *   0  @ref NK_HTTP_SERVER_MAX_CONNECTION
	 *
	 * @return
	 */
	NK_Int
	(*doEventLoop)(NK_This, NK_UInt16 port, NK_Size backlog);

	/**
	 * @brief
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param
	 * @return
	 */
	NK_Int
	(*finishEventLoop)(NK_This);


	/**
	 * @brief
	 *   @ref NK_SPook2 
	 *
	 * @param NK_This [in]
	 *  this 
	 *
	 * @param SPook
	 * @return
	 */
	NK_Int
	(*attachSPook)(NK_This, NK_SPook2 *SPook, NK_PChar name);

	/**
	 * @brief
	 *   @ref NK_SPook2 
	 *
	 * @param NK_This [in]
	 *  this 
	 *
	 * @return
	 */
	NK_Int
	(*detachSPook)(NK_This);


	/**HandleBypassHTTP
	 * @brief
	 *  
	 */
	NK_Size
	(*connection)(NK_This);

	/**
	 * @brief
	 *  
	 */
	NK_UInt16
	(*port)(NK_This);


	/**
	 * @brief
	 *  
	 *
	 * @details
	 *
	 *
	 * @param port [in]
	 *  
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*changePort)(NK_This, NK_UInt16 port);


	/**
	 * @brief
	 *   CGI 
	 * @details
	 *   @ref NK_HTTPServer::addCGI() \n
	 *   CGI \n
	 *   @ref NK_HTTPServer::addCGI() \n
	 *   @ref NK_HTTPServer::addCGI()  @ref NK_HTTPServer::addCGI() 
	 *
	 * @param prefix [in]
	 *  
	 * @param access [in]
	 *  
	 * @param Users [in]
	 *  
	 * @param OnEventLoop [in]
	 *  CGI 
	 * @param ctx [in]
	 *  CGI 
	 *
	 */
	NK_Int
	(*addCGIPrefix)(NK_This, NK_PChar uriPrefix, Nk_HTTPAccessAuth access, NK_HTTPAccessUsers *Users, NK_HTTPServerOnCGI OnEventLoop, NK_PVoid ctx);


	/**
	 * @brief
	 *  
	 * @details
	 *   HTTP  fopen/fclose/fread \n
	 *  
	 *
	 * @param access [in]
	 *  
	 * @param Users [in]
	 *  
	 * @param OnFileHandle [in]
	 *  
	 * @param ctx [in]
	 *  
	 *
	 */
	NK_Int
	(*addNoFileSystemFileHandle)(NK_This, NK_HTTPServerOnNoFileSystemFileHandle OnFileHandle, NK_PVoid ctx);

	/**
	 * @brief
	 *  
	 *
	 * @details
	 *  /  /index.html
	 *
	 * @param uri [in]
	 *  
	 * @param uri2 [in]
	 *   NK_Nil  @ref uri 
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*alias)(NK_This, NK_PChar uri, NK_PChar uri2);


#undef NK_This
} NK_HTTPServer;
#pragma pack(pop)


/**
 * @brief
 *   HTTPServer 
 * @details
 *
 *
 * @param Alloctr [in]
 *  
 *
 * @return
 *   HTTPServer  Nil
 */
NK_API NK_HTTPServer *
NK_HTTPServer_Create(NK_Allocator *Alloctr, NK_HTTPServerConfiguration *Configuration);

/**
 * @brief
 *   HTTPServer 
 * @details
 *  @ref HTTPServer_r  Nil
 *
 * @param HTTPServer_r [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_HTTPServer_Free (NK_HTTPServer **HTTPServer_r);


/**
 * @brief
 *   HTTP  Date \n
 *
 * @param[in] utc
 *  UTC \n
 *
 * @param[out] stack
 *  \n
 *
 * @param[in] stacklen
 *  \n
 *
 * @retval 
 *  \n
 *
 * @retval Nil
 *  \n
 *
 */
NK_API const NK_PChar
NK_HTTPServer_Date(NK_UTC1970 utc, NK_PChar stack, NK_Size stacklen);

/**
 * @brief
 *  
 * @details
 *   HTTP  HTTP \n
 *   HTTP 
 *
 * @param Server [in]
 *  HTTP 
 * @param data [in]
 *  
 * @param len [in]
 *  
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 *
 * @return
 *   -1
 *
 */
NK_API NK_SSize
NK_HTTPServer_BypassEcho(NK_HTTPServer *Server, NK_PByte data, NK_Size len, NK_PByte stack, NK_Size stacklen);


NK_CPP_EXTERN_END
#endif /* NK_HTTP_SERVER_H_ */



