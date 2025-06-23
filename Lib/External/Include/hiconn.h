

#include <NkEmbedded/thread.h>
#include <NkEmbedded/spook2.h>


#if !defined(NK_N1_HIKVISION_H_)
#define NK_N1_HIKVISION_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
extern NK_PChar
NK_Hiconn_SerialNumber();


/**
 * 
 *
 * @param bStart
 * @return
 */
extern NK_Int
NK_Hiconn_DiscoveryListener(NK_Boolean bStart);

/**
 * 
 */
extern NK_Int
NK_Hiconn_AddUser(NK_PChar user, NK_PChar password, NK_UInt32 forbidden);


/**
 * 
 *
 * @param[in]		user			
 *
 * @return		 0
 */
extern NK_Int
NK_Hiconn_DropUser(NK_PChar user);

/**
 * 
 * 
 *  @ref forbidden 
 *
 * @param[in]		cuser			
 * @param[in]		cpassword		
 * @param[out]		forbidden		
 *
 * @return		 True False
 */
extern NK_Boolean
NK_Hiconn_ChallengeUser(NK_PChar cuser, NK_PChar cpassword, NK_UInt32 *forbidden);

/**
 * 
 *
 * @param[in]		userID			
 * @param[out]		forbidden		
 *
 * @return		 True @ref forbidden  False
 */
extern NK_Boolean
NK_Hiconn_CheckOnliner(NK_Int userID, NK_UInt32 *forbidden);

/**
 * 
 *
 * @param[in]		hwaddr			
 * @param[in]		cuser			 Nil  @ref hwaddr
 * @param[out]		userID			
 * @param[out]		forbidden		
 *
 * @return		 True @ref userID  @ref forbidden  False
 */
extern NK_Boolean
NK_Hiconn_HasOnliner(NK_PChar hwaddr, NK_PChar cuser, NK_UInt32 *userID, NK_UInt32 *forbidden);

extern NK_Int
NK_Hiconn_TouchOnliner(NK_Int userID);

extern NK_Int
NK_Hiconn_UserLogin(NK_PChar hwaddr, NK_PChar cuser, NK_PChar cpassword, NK_Int *userID);

/**
 * 
 *
 * @param[in]		userID			
 *
 * @return		 0
 */
extern NK_Int
NK_Hiconn_UserLogout(NK_Int userID);

/**
 * 
 *
 */
extern NK_Void
NK_Hiconn_DumpUser();

/**
 * / Hiconn  Sbook 
 *
 *
 * @param[in]		Sbook			
 * @param[in]		bind			/
 *
 * @return		 0 -1
 */
extern NK_Int
NK_Hiconn_StartServer(NK_Boolean start, NK_UInt16 port);

/**
 *  Hiconn 
 *  @ref NK_Hiconn_StartServer() 
 *
 * @param[in]		port			
 *
 * @return		 0 -1 @ref NK_Hiconn_StartServer() 
 */
extern NK_Int
NK_Hiconn_SetServerPort(NK_UInt16 port);


/**
 *  Hiconn 
 *  @ref NK_Hiconn_StartServer() 
 *
 * @param[out]		port			
 *
 * @return		 0 -1 @ref NK_Hiconn_StartServer() 
 */
extern NK_Int
NK_Hiconn_GetServerPort(NK_UInt16 *port);


NK_CPP_EXTERN_END
#endif
