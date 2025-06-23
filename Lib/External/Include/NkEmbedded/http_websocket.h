
/**
 * WebSocket 
 *  url
 *
 */

#include <NkEmbedded/http_server.h> ///< FIXME

#if !defined(NK_HTTP_WEB_SOCKET_H_)
#define NK_HTTP_WEB_SOCKET_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 *  WebSocket 
 */
#define NK_HTTP_WS_OPTYPE_CONTINUATION (0x00) ///< Denotes a continuation frame.
#define NK_HTTP_WS_OPTYPE_TEXT         (0x01) ///< Denotes a text frame.
#define NK_HTTP_WS_OPTYPE_BINARY       (0x02) ///< Denotes a binary frame.
#define NK_HTTP_WS_OPTYPE_CONN_CLOSE   (0x08) ///< Denotes a connection close.
#define NK_HTTP_WS_OPTYPE_PING         (0x09) ///< Denotes a ping.
#define NK_HTTP_WS_OPTYPE_PONG         (0x0a) ///< Denotes a pong.

/**
 * @macro
 *  
 */
#define NK_HTTP_WS_MASKKEY_SZ          (4)

/**
 * @macro
 *  
 */
#define NK_HTTP_WS_MIN_FRAME_HEAD_SZ   (2)

/**
 * @macro
 *  
 */
#define NK_HTTP_WS_MAX_FRAME_HEAD_SZ   (NK_HTTP_WS_MIN_FRAME_HEAD_SZ + 8 + NK_HTTP_WS_MASKKEY_SZ)

/**
 * @brief
 *  WebSocket \n
 *   WebSocket  13
 */
typedef struct Nk_HTTPWSFrameHeadField {

	NK_Size size;              ///< 

	NK_Boolean fin;            ///< FIN 
	NK_Boolean mask;           ///< 
	NK_UInt32 optype;          ///< 
	NK_Size extraLenBytes;     ///<  028
	NK_Size64 payloadlen;      ///< 

	/// 
	NK_Byte maskingKey[NK_HTTP_WS_MASKKEY_SZ];

} NK_HTTPWSFrameHeadField;


NK_API NK_SockTCP *
NK_HTTPWS_Handshake(NK_Allocator *Alloctr, NK_PChar url, NK_PChar username, NK_PChar passphrase, NK_Int us);

/**
 * @brief
 *  WebSocket 
 * @brief
 *   CGI  WebSocket  13 \n
 *   CGI  WebSocket \n
 *   @ref Conn 
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param Session [in]
 *  CGI 
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_HTTPWS_HandshakeAns(NK_SockTCP *ConnTCP, NK_HTTPServerSession *Session);


/**
 * @brief
 *  
 * @details
 *   CGI  @ref NK_HTTPServer_WSHandshakeAns()  WebSocket \n
 *   @ref Conn  @ref NK_Socket::peekBuffer()  WebSocket \n
 *   Socket \n
 *   Socket  @ref NK_HTTPWS_WaitFrame()\n
 *   @ref HeadField 
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param HeadField [out]
 *  
 *
 * @return
 *   True @ref HeadField  False
 *
 */
NK_API NK_Boolean
NK_HTTPWS_PredictFrame(NK_SockTCP *ConnTCP, NK_HTTPWSFrameHeadField *HeadField);

/**
 * @brief
 *  
 * @details
 *   @ref NK_HTTPWS_PredictFrame() \n
 *   @ref NK_Socket::canRead() \n
 *   -1
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param HeadField [out]
 *  
 * @param wait_us [in]
 *  \n
 *   0  @ref NK_HTTPWS_PredictFrame() \n
 *   -1 
 *
 * @return
 *   @ref NK_HTTPWS_PredictFrame() 
 */
NK_API NK_SSize
NK_HTTPWS_WaitFrame(NK_SockTCP *ConnTCP, NK_HTTPWSFrameHeadField *HeadField, NK_Int wait_us);

/**
 * @brief
 *  
 * @details
 *   @ref stack \n
 *   @ref NK_HTTPWS_PredictFrame()  @ref NK_HTTPWS_WaitFrame() \n
 *   @ref NK_HTTPWS_PredictFrame()  @ref NK_HTTPWS_WaitFrame()  @ref stacklen \n
 *   @ref stacklen 0
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param HeadField [out]
 *  
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 *
 * @return
 *   0 -1
 *
 */
NK_API NK_SSize
NK_HTTPWS_RecvFrame(NK_SockTCP *ConnTCP, NK_HTTPWSFrameHeadField *HeadField, NK_PByte stack, NK_Size64 stacklen);


/**
 * @brief
 *  
 * @details
 *   @ref NK_HTTPWS_RecvFrame() \n
 *   @ref wait_us\n
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param HeadField [out]
 *  
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 * @param wait_us [in]
 *  \n
 *   0  @ref NK_HTTPWS_PredictFrame() \n
 *   -1 
 *
 * @return
 *   0 -1
 *
 */
NK_API NK_SSize
NK_HTTPWS_RecvFrameEx(NK_SockTCP *ConnTCP, NK_HTTPWSFrameHeadField *HeadField, NK_PByte stack, NK_Size64 stacklen, NK_Int wait_us);


/**
 * @macro
 *  
 */
#define NK_HTTP_WS_MASK_PAYLOAD(__mask, __payload, __payloadlen) \
	do {\
		NK_Int __i = 0;\
		for (__i = 0; __i < __payloadlen; ++__i) {\
			*((NK_PByte)(__payload) + __i) = *((NK_PByte)(__payload) + __i) ^ *((NK_PByte)(__mask) + __i % 4);\
		}\
	} while(0)

/**
 * @macro
 *  
 */
#define NK_HTTP_WS_UMASK_PAYLOAD(__mask, __payload, __payloadlen) NK_HTTP_WS_MASK_PAYLOAD(__mask, __payload, __payloadlen)

/**
 * @brief
 *  
 * @details
 *  
 *
 * @param Conn [in]
 *  CGI  TCP 
 * @param optype [in]
 *  
 * @param mask [in]
 *  
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_HTTPWS_SendFrame(NK_SockTCP *ConnTCP, NK_UInt32 optype, NK_Boolean mask, NK_PByte data, NK_Size64 len);

/**
 * @macro
 *   Ping 
 */
#define NK_HTTPWS_Ping(__Conn) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_PING, NK_False, NK_Nil, 0)

/**
 * @macro
 *   Pong 
 */
#define NK_HTTPWS_Pong(__Conn) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_PONG, NK_False, NK_Nil, 0)

/**
 * @macro
 *   Close 
 */
#define NK_HTTPWS_Close(__Conn) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_CONN_CLOSE, NK_False, NK_Nil, 0)

/**
 * @macro
 *  
 */
#define NK_HTTPWS_SendTextToServer(__Conn, __text) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_TEXT, NK_True, (NK_PByte)(__text), strlen(__text))

/**
 * @macro
 *  
 */
#define NK_HTTPWS_SendTextToClient(__Conn, __text) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_TEXT, NK_False, (NK_PByte)(__text), strlen(__text))


/**
 * @macro
 *  
 */
#define NK_HTTPWS_SendBinaryToServer(__Conn, __bin, __len) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_BINARY, NK_True, (NK_PByte)(__bin), (__len))

/**
 * @macro
 *  
 */
#define NK_HTTPWS_SendBinaryToClient(__Conn, __bin, __len) \
	NK_HTTPWS_SendFrame(__Conn, NK_HTTP_WS_OPTYPE_BINARY, NK_False, (NK_PByte)(__bin), (__len))


NK_CPP_EXTERN_END
#endif /* NK_HTTP_WEB_SOCKET_H_ */
