/**
 * HTTP 
 *
 */

#include <NkUtils/types.h>
#include <NkUtils/allocator.h>
#include <NkUtils/str_list.h>
#include <NkUtils/assert.h>

#ifndef NK_HTTP_UTILS_H_
# define NK_HTTP_UTILS_H_
NK_CPP_EXTERN_BEGIN


/**
 * HTTP 
 */
#define NK_HTTP_CRLF "\r\n"

/**
 * @macro
 *   HTTP 
 */
#define NK_HTTP_LIKE_PROTO_NAME_MAX_LEN  (16)

/**
 * HTTP 
 */
typedef enum Nk_HTTPCode
{
	NK_HTTP_CODE_CONTINUE = (100),                       //!< NK_HTTP_CODE_CONTINUE
	NK_HTTP_CODE_SWITCHING_PROTOCOLS = (101),            //!< NK_HTTP_CODE_SWITCHING_PROTOCOLS
	NK_HTTP_CODE_OK = (200),                             //!< NK_HTTP_CODE_OK
	NK_HTTP_CODE_CREATED = (201),                        //!< NK_HTTP_CODE_CREATED
	NK_HTTP_CODE_ACCEPTED = (202),                       //!< NK_HTTP_CODE_ACCEPTED
	NK_HTTP_CODE_NON_AUTHORITATIVE_INFOMATION = (203),   //!< NK_HTTP_CODE_NON_AUTHORITATIVE_INFOMATION
	NK_HTTP_CODE_NO_CONTENT = (204),                     //!< NK_HTTP_CODE_NO_CONTENT
	NK_HTTP_CODE_RESET_CONTENT = (205),                  //!< NK_HTTP_CODE_RESET_CONTENT
	NK_HTTP_CODE_PARTIAL_CONTENT = (206),                //!< NK_HTTP_CODE_PARTIAL_CONTENT
	NK_HTTP_CODE_MULTIPLE_CHOICES = (300),               //!< NK_HTTP_CODE_MULTIPLE_CHOICES
	NK_HTTP_CODE_MOVED_PERMANENTLY = (301),              //!< NK_HTTP_CODE_MOVED_PERMANENTLY
	NK_HTTP_CODE_FOUND = (302),                          //!< NK_HTTP_CODE_FOUND
	NK_HTTP_CODE_SEE_OTHER = (303),                      //!< NK_HTTP_CODE_SEE_OTHER
	NK_HTTP_CODE_NOT_MODIFIED = (304),                   //!< NK_HTTP_CODE_NOT_MODIFIED
	NK_HTTP_CODE_USE_PROXY = (305),                      //!< NK_HTTP_CODE_USE_PROXY
	NK_HTTP_CODE_TEMPORARY_REDIRECT = (307),             //!< NK_HTTP_CODE_TEMPORARY_REDIRECT
	NK_HTTP_CODE_BAD_REQUEST = (400),                    //!< NK_HTTP_CODE_BAD_REQUEST
	NK_HTTP_CODE_UNAUTHORIZED = (401),                   //!< NK_HTTP_CODE_UNAUTHORIZED
	NK_HTTP_CODE_PAYMENT_REQUIRED = (402),               //!< NK_HTTP_CODE_PAYMENT_REQUIRED
	NK_HTTP_CODE_FORBIDDEN = (403),                      //!< NK_HTTP_CODE_FORBIDDEN
	NK_HTTP_CODE_NOT_FOUND = (404),                      //!< NK_HTTP_CODE_NOT_FOUND
	NK_HTTP_CODE_METHOD_NOT_ALLOWED = (405),             //!< NK_HTTP_CODE_METHOD_NOT_ALLOWED
	NK_HTTP_CODE_NOT_ACCEPTABLE = (406),                 //!< NK_HTTP_CODE_NOT_ACCEPTABLE
	NK_HTTP_CODE_PROXY_AUTHENTICATION_REQUIRED = (407),  //!< NK_HTTP_CODE_PROXY_AUTHENTICATION_REQUIRED
	NK_HTTP_CODE_REQUEST_TIME_OUT = (408),               //!< NK_HTTP_CODE_REQUEST_TIME_OUT
	NK_HTTP_CODE_CONFLICT = (409),                       //!< NK_HTTP_CODE_CONFLICT
	NK_HTTP_CODE_GONE = (410),                           //!< NK_HTTP_CODE_GONE
	NK_HTTP_CODE_LENGTH_REQUIRED = (411),                //!< NK_HTTP_CODE_LENGTH_REQUIRED
	NK_HTTP_CODE_PRECONDITION_FAILED = (412),            //!< NK_HTTP_CODE_PRECONDITION_FAILED
	NK_HTTP_CODE_REQUEST_ENTITY_TOO_LARGE = (413),       //!< NK_HTTP_CODE_REQUEST_ENTITY_TOO_LARGE
	NK_HTTP_CODE_REQUEST_URI_TOO_LARGE = (414),          //!< NK_HTTP_CODE_REQUEST_URI_TOO_LARGE
	NK_HTTP_CODE_UNSUPPORTED_MEDIA_TYPE = (415),         //!< NK_HTTP_CODE_UNSUPPORTED_MEDIA_TYPE
	NK_HTTP_CODE_REQUESTED_RANGE_NOT_SATISFIABLE = (416),//!< NK_HTTP_CODE_REQUESTED_RANGE_NOT_SATISFIABLE
	NK_HTTP_CODE_EXPECTATION_FAILED = (417),             //!< NK_HTTP_CODE_EXPECTATION_FAILED
	NK_HTTP_CODE_INTERNAL_SERVER_ERROR = (500),          //!< NK_HTTP_CODE_INTERNAL_SERVER_ERROR
	NK_HTTP_CODE_NOT_IMPLEMENTED = (501),                //!< NK_HTTP_CODE_NOT_IMPLEMENTED
	NK_HTTP_CODE_BAD_GATEWAY = (502),                    //!< NK_HTTP_CODE_BAD_GATEWAY
	NK_HTTP_CODE_SERVICE_UNAVAILABLE = (503),            //!< NK_HTTP_CODE_SERVICE_UNAVAILABLE
	NK_HTTP_CODE_GATEWAY_TIME_OUT = (504),               //!< NK_HTTP_CODE_GATEWAY_TIME_OUT
	NK_HTTP_CODE_HTTP_VERSION_NOT_SUPPORTED = (505),     //!< NK_HTTP_CODE_HTTP_VERSION_NOT_SUPPORTED

} NK_HTTPCode;


/**
 *  MIME\n
 *  MIME file.txt
 *
 */
NK_API NK_PChar
NK_HTTPUtils_FileMIME(NK_PChar file_name);


/**
 *  HTTP 
 *
 * @param[in]		code		HTTP 
 *
 * @return	
 */
NK_API NK_PChar
NK_HTTPUtils_ReasonPhrase(NK_UInt32 code);


/**
 * @brief
 *
 * @details
 *   @ * / + 
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 *
 */
NK_API NK_Int
NK_HTTPUtils_Escape(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *  URI \n
 *  UTF-8 \n
 *  @ref enc  @ref uri 
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 */
NK_API NK_Int
NK_HTTPUtils_Unescape(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *  URI \n
 *  UTF-8 
 *
 * @details
 *   ~ ! @ # $ & * ( ) = : / , ; ? + 
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 */
NK_API NK_Int
NK_HTTPUtils_EncodeURI(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *  URI \n
 *  UTF-8 \n
 *  @ref enc  @ref uri 
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 */
NK_API NK_Int
NK_HTTPUtils_DecodeURI(NK_PChar str, NK_PChar trans, NK_Size *trans_len);


/**
 *
 * @details
 *   ~ ! * ( ) 
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 *
 */
NK_API NK_Int
NK_HTTPUtils_EncodeURIComponent(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *  URI \n
 *  UTF-8 \n
 *  @ref enc  @ref uri 
 *
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 */
NK_API NK_Int
NK_HTTPUtils_DecodeURIComponent(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *
 * @details
 *   - . _ ~ 
 * "Unreserved"URI (Uniform Resource Identifier) URIRFC 3986
 * ABNFAugmented Backus-Naur Formunreservedunreserved = ALPHA / DIGIT / "-" / "." / "_" / "~"
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 *
 */
NK_API NK_Int
NK_HTTPUtils_EncodeURIFull(NK_PChar str, NK_PChar trans, NK_Size *trans_len);

/**
 *  URI \n
 *  UTF-8 \n
 *  @ref enc  @ref uri 
 *
 *
 * @param str [in]
 *  
 * @param trans [out]
 *  
 * @param trans_len [in,out]
 *  
 *
 * @return
 *   0 @ref trans  -1
 */
NK_API NK_Int
NK_HTTPUtils_DecodeURIFull(NK_PChar str, NK_PChar trans, NK_Size *trans_len);



/**
 * URL 
 */
#pragma pack(push, 4)
typedef struct Nk_HTTPURL
{
	NK_PChar protocol;
	NK_PChar host;
	NK_UInt16 port;
	NK_PChar abs_path;
	NK_PChar query;

	/**
	 * 
	 */
#if defined(__ECOS)
	NK_Byte reserved[128];
#else
	NK_Byte reserved[1024 * 5];
#endif
} NK_HTTPURL;
#pragma pack(pop)

/**
 *  @ref NK_HTTPURL 
 */
#define NK_HTTP_URL_DUMP(__URL) \
	do{\
		NK_TermTable Tbl;\
		NK_TermTbl_BeginDraw(&Tbl, "URL", 96, 4);\
		NK_TermTbl_PutKeyValue(&Tbl, NK_True, "Protocol", "%s", (__URL)->protocol);\
		NK_TermTbl_PutKeyValue(&Tbl, NK_True, "Host", "%s", (__URL)->host);\
		NK_TermTbl_PutKeyValue(&Tbl, NK_True, "Port", "%d", (NK_Int)((__URL)->port));\
		NK_TermTbl_PutKeyValue(&Tbl, NK_True, "Absolute Path", "%s", (__URL)->abs_path);\
		if (NK_Nil != (__URL)->query) {\
			NK_TermTbl_PutKeyValue(&Tbl, NK_True, "Query String", "%s", (__URL)->query);\
		}\
		NK_TermTbl_EndDraw(&Tbl);\
	} while(0)


/**
 * @brief
 *   URI @ref uri \n
 *   /  \ \n
 *
 * @param[in] uri
 *   URI \n
 *
 * @param[out] stack
 *  \n
 *
 * @param[in] stacklen
 *  \n
 *
 * @retval >=0
 *   URI  @ref stack\n
 *
 * @retval -1
 *  \n
 */
NK_API NK_SSize
NK_HTTPUtils_StripURI(NK_PChar uri, NK_PChar stack, NK_Size stacklen);


/**
 *  URL 
 */
NK_API NK_Int
NK_HTTPUtils_ParseURL(NK_PChar url, NK_HTTPURL *URL);

/**
 * @brief
 *  \n
 */
NK_API NK_StrList *
NK_HTTPUtils_ParseQuery(NK_Allocator *Alloctr, NK_PChar query);


/**
 * HTTPHeadField 
 */
typedef struct Nk_HTTPHeadField {
#define NK_This struct Nk_HTTPHeadField *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * /
	 */
	NK_Boolean isRequest;

	/**
	 * 
	 */
	NK_PChar protocol;

	/**
	 * 
	 */
	NK_UInt32 ver_maj, ver_min;

	/**
	 *  isRequest  True 
	 */
	struct {
		NK_PChar method;
		NK_PChar abs_path;
		NK_PChar query;
	};
	/**
	 *  isRequest  False 
	 */
	struct {
		NK_UInt32 code;
		NK_PChar reason_phrase;
	};

	/**
	 * 
	 */
	NK_Int
	(*setProtocol)(NK_This, NK_PChar protocol, NK_Int ver_maj, NK_Int ver_min);

	/**
	 * 
	 */
	NK_Int
	(*setRequest)(NK_This, NK_PChar method, NK_PChar abs_path, NK_PChar query);

	/**
	 * 
	 */
	NK_Int
	(*setResponse)(NK_This, NK_UInt32 status_code, NK_PChar reason_phrase);

	/**
	 * \n
	 *  -1
	 *
	 */
	NK_Int
	(*addQuery)(NK_This, NK_PChar key, NK_PChar fmt, ...);

	/**
	 * \n
	 *  -1
	 *
	 * @return		 0 -1
	 */
	NK_Int
	(*dropQuery)(NK_This, NK_PChar key);

	/**
	 *  Query 
	 */
	NK_Size
	(*numberOfQuery)(NK_This);

	/**
	 *  Query 
	 *
	 * @param[in]			id				Query 
	 * @param[out]			key				Query 
	 * @param[out]			value			Query 
	 *
	 * @return		 0 -1
	 */
	NK_Int
	(*indexOfQuery)(NK_This, NK_Int id, NK_PChar *key, NK_PChar *value);

	/**
	 * \n
	 *  -1
	 *
	 */
	NK_PChar
	(*getQuery)(NK_This, NK_PChar key, NK_PChar def);

	/**
	 * 
	 *
	 */
	NK_Boolean
	(*hasQuery)(NK_This, NK_PChar key);

	/**
	 * 
	 *
	 */
	NK_Int
	(*addOption)(NK_This, NK_Boolean overwrite, NK_PChar opt, NK_PChar fmt, ...);

	/**
	 * 
	 *
	 * @return		 0 -1
	 */
	NK_Int
	(*dropOption)(NK_This, NK_Boolean all, NK_PChar opt);

	/**
	 * 
	 *
	 * @return		
	 */
	NK_Size
	(*numberOfOption)(NK_This);

	/**
	 * 
	 *
	 * @param[in]			id				
	 * @param[out]			key				
	 * @param[out]			value			
	 *
	 * @return		 0 @ref opt  @ref value 
	 */
	NK_Int
	(*indexOfOption)(NK_This, NK_Int id, NK_PChar *key, NK_PChar *value);


	/**
	 * 
	 *
	 * @param[in]			key				
	 * @param[in]			def				 @ref opt  Nil
	 *
	 * @return		 @ref def 
	 */
	NK_PChar
	(*getOption)(NK_This, NK_PChar key, NK_PChar def);

	/**
	 * 
	 *
	 */
	NK_SSize
	(*hasOption)(NK_This, NK_PChar opt);

	/**
	 * 
	 *
	 */
	NK_Int
	(*toText)(NK_This, NK_PChar text, NK_Size *text_len);

#undef NK_This
} NK_HTTPHeadField;

/**
 * @macro
 *   NK_HTTPHeadField
 */
#define NK_HTTP_HEAD_FIELD_DUMP(__HeadField) \
	do{\
		NK_TermTable Table;\
		NK_Size number = 0;\
		NK_PChar key = NK_Nil;\
		NK_PChar value = NK_Nil;\
		NK_Int i = 0;\
		\
		NK_CHECK_POINT();\
		NK_TermTbl_BeginDraw(&Table, "HTTP Head Filed", 96, 4);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Protocol", "%s %u.%u",\
				(__HeadField)->protocol, (__HeadField)->ver_maj, (__HeadField)->ver_min);\
		if ((__HeadField)->isRequest) {\
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Method", "%s", (__HeadField)->method);\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Absolute Path", "%s", (__HeadField)->abs_path);\
			number = (__HeadField)->numberOfQuery((__HeadField));\
			NK_TermTbl_PutText(&Table, NK_True, "Query String (%u)", number);\
			for (i = 0; i < (NK_Int)number; ++i) {\
				if (0 == (__HeadField)->indexOfQuery((__HeadField), i, &key, &value)) {\
					NK_TermTbl_PutKeyValue(&Table, (i == number - 1), key, "%s", value);\
				}\
			}\
		} else {\
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Code", "%u", (__HeadField)->code);\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Reason Phrase", "%s", (__HeadField)->reason_phrase);\
		}\
		\
		number = (__HeadField)->numberOfOption((__HeadField));\
		NK_TermTbl_PutText(&Table, NK_True, "Option Tag (%u)", number);\
		for (i = 0; i < (NK_Int)number; ++i) {\
			if (0 == (__HeadField)->indexOfOption((__HeadField), i, &key, &value)) {\
				NK_TermTbl_PutKeyValue(&Table, (i == number - 1), key, "%s", value);\
			}\
		}\
		NK_TermTbl_EndDraw(&Table);\
	} while(0)



/**
 * @macro
 *   Host 
 */
#define NK_HTTP_HEAD_FIELD_HOST(__HeadField, __str_host) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Host");\
			(__HeadField)->addOption((__HeadField), NK_False, "Host", "%s", __str_host);\
		}\
	} while(0)

/**
 *  Server 
 */
#define NK_HTTP_HEAD_FIELD_SERVER(__HeadField, __str_server, __uint_ver1, __uint_ver2) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Server");\
			if (0 != (__uint_ver1) && 0 != (__uint_ver2)) {\
				(__HeadField)->addOption((__HeadField), NK_True, "Server", "%s / %u.%u", (__str_server), (__uint_ver1), (__uint_ver2));\
			} else {\
				(__HeadField)->addOption((__HeadField), NK_True, "Server", "%s", (__str_server));\
			}\
		}\
	} while(0)

/**
 * @macro
 *   Content-Type 
 */
#define NK_HTTP_HEAD_FIELD_CONTENT_TYPE(__HeadField, __str_type) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Content-Type");\
			(__HeadField)->addOption((__HeadField), NK_False, "Content-Type", "%s", (__str_type));\
		}\
	} while(0)

/**
 * @macro
 *   Content-Length 
 */
#define NK_HTTP_HEAD_FIELD_CONTENT_LENGTH(__HeadField, __uint_len) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Content-Length");\
			(__HeadField)->addOption((__HeadField), NK_False, "Content-Length", "%u", (__uint_len));\
		}\
	} while(0)

/**
 * @macro
 *   Content-Encoding 
 */
#define NK_HTTP_HEAD_FIELD_CONTENT_ENCODING(__HeadField, __encoding) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Content-Encoding");\
			if (NK_Nil != (__encoding) && strlen(__encoding) > 0) {\
				(__HeadField)->addOption((__HeadField), NK_False, "Content-Encoding", "%s", (__encoding));\
			}\
		}\
	} while (0)


/**
 * @macro
 *   Content-Length 
 */
#define NK_HTTP_HEAD_FIELD_CONNECTION(__HeadField, __uint_alive_s) \
	do {\
		if (NK_Nil != (__HeadField)) {\
			(__HeadField)->dropOption((__HeadField), NK_True, "Connection");\
			(__HeadField)->dropOption((__HeadField), NK_True, "Keep-Alive");\
			(__HeadField)->addOption((__HeadField), NK_False, "Connection", "%s", (__uint_alive_s > 0) ? "keep-alive" : "close");\
			if (__uint_alive_s > 0) {\
				NK_UInt32 timeout = __uint_alive_s;\
				timeout = timeout < 60U ? timeout : 60U;\
				(__HeadField)->addOption((__HeadField), NK_False, "Keep-Alive", "timeout=%u, max=%u", timeout, 60U);\
			}\
		}\
	} while(0)



/**
 * @brief
 *   HTTP 
 *   HTTP  HTTP 
 *  
 *
 * @param[in] package
 * 	
 * @param[in,out] pack_size
 * 	 @package 
 * @param protocol [out]
 * 	
 * @param ver_maj [out]
 * 	
 * @param ver_min [out]
 * 	
 *
 * @return
 *   HTTP  HTTP 0 -1
 *
 */
NK_API NK_Int
NK_HTTPUtils_ExtractHeadField(NK_PChar package, NK_Size *pack_size, NK_PChar protocol, NK_Int *ver_maj, NK_Int *ver_min);


/**
 * @brief
 *   HTTP  HTTP 
 * @details
 *   @ref NK_HTTPUtils_ExtractHeadField 
 *
 * @param[in] package
 * 	
 * @param[in] len
 * 	
 * @param protocol [out]
 * 	
 * @param ver_maj [out]
 * 	
 * @param ver_min [out]
 * 	
 *
 * @return
 *   HTTP  HTTP  0  -1
 */
NK_API NK_SSize
NK_HTTPUtils_DetectHeadField(NK_PChar package, NK_Size len, NK_PChar protocol, NK_Int *ver_maj, NK_Int *ver_min);


/**
 * @brief
 *  
 * @details
 *   @ref NK_HTTPUtils_DetectHeadField \n
 *   @ref protocol 
 *
 * @param[in] package
 * 	
 * @param[in] len
 * 	
 * @param protocol [in]
 * 	
 * @param ver_maj [out]
 * 	
 * @param ver_min [out]
 * 	
 *
 * @return
 *   -1
 */
NK_API NK_SSize
NK_HTTPUtils_DetectIndicatedHeadField(NK_PChar package, NK_Size len, NK_PChar protocol, NK_Int *ver_maj, NK_Int *ver_min);

/**
 * @macro
 *   HTTP 
 */
#define NK_HTTPUtils_DetectHTTPHeadField(__package, __len, __ver_maj, __ver_min) \
	NK_HTTPUtils_DetectIndicatedHeadField((__package), (__len), "HTTP", (__ver_maj), (__ver_min));

/**
 * @macro
 *   RTSP 
 */
#define NK_HTTPUtils_DetectRTSPHeadField(__package, __len, __ver_maj, __ver_min) \
	NK_HTTPUtils_DetectIndicatedHeadField((__package), (__len), "RTSP", (__ver_maj), (__ver_min));


/**
 *  HTTP \n
 *  @ref NK_HTTPUtils_ExtractHeadField()  @ref NK_HTTPUtils_CreateHeadField()\n
 *  @ref protocol  Nil \n
 * 
 *
 */
NK_API NK_HTTPHeadField *
NK_HTTPUtils_ParseHeadField(NK_Allocator *Alloctr, NK_PChar protocol, NK_PChar package, NK_Size *len);

/**
 * @brief
 *   HTTPHeadField 
 *
 * @return
 *   HTTP  Nil
 */
NK_API NK_HTTPHeadField *
NK_HTTPUtils_CreateHeadField(NK_Allocator *Alloctr, NK_PChar protocol, NK_UInt32 ver_maj, NK_UInt32 ver_min);

/**
 * @brief
 *   HTTPHeadField 
 *
 * @return
 *   HTTP  Nil
 */
NK_API NK_Int
NK_HTTPUtils_FreeHeadField(NK_HTTPHeadField **Field_r);


/**
 * @brief
 *  
 * @detais
 *   @ref Headfield  @ref stack\n
 *   @ref Headfield \n
 *   @ref Headfield  Content-Type 
 *
 * @param Headfield [in]
 *  
 * @param content [in]
 *   Nil 
 * @param contentlen [in]
 *   0 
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
NK_HTTPUtils_SimplePacket(NK_HTTPHeadField *Headfield, NK_PByte content, NK_Size contentlen, NK_PByte stack, NK_Size stacklen);

/**
 * @brief
 *  
 * @detais
 *   @ref Headfield  @ref stack\n
 *   @ref Headfield \n
 *   @ref Headfield  Content-Type 
 *
 * @param ver [in]
 *  1.0 Nil  1.1 
 * @param method [in]
 *  
 * @param abspath [in]
 *  url
 * @param agent [in]
 *   User-Agent  Nil 
 * @param contenttype [in]
 *   Content-Type  Nil 
 * @param content [in]
 *   Nil 
 * @param contentlen [in]
 *   0 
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
NK_HTTPUtils_SimplePacketRequest(NK_PChar ver, NK_PChar method, NK_PChar abspath, NK_PChar agent, NK_PChar contenttype, NK_PByte content, NK_Size contentlen, NK_PByte stack, NK_Size stacklen);


/**
 * @brief
 *  
 * @detais
 *   @ref Headfield  @ref stack\n
 *   @ref Headfield \n
 *   @ref Headfield  Content-Type 
 *
 * @param ver [in]
 *  1.0 Nil  1.1 
 * @param protocol [in]
 *   Nil  HTTP
 * @param code [in]
 *  
 * @param server [in]
 *   Server  Nil 
 * @param contenttype [in]
 *   Content-Type  Nil 
 * @param content [in]
 *   Nil 
 * @param contentlen [in]
 *   0 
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
NK_HTTPUtils_SimplePacketResponse(NK_PChar ver, NK_PChar protocol, NK_HTTPCode code, NK_PChar server, NK_PChar contenttype, NK_PByte content, NK_Size contentlen, NK_PByte stack, NK_Size stacklen);




NK_CPP_EXTERN_END
#endif /* NK_HTTP_UTILS_H_ */

