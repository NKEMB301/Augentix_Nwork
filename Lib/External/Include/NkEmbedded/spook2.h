
/**
 * @brief
 *  SPook 2.0 \n
 *   TCP  TCP \n
 *   TCP  HTTPRTSP 
 */


//#include <NkUtils/allocator.h>
#include <NkEmbedded/socket.h>
#include <NkEmbedded/thread.h>

#if !defined(NK_EMB_SPOOK2_H_)
#define NK_EMB_SPOOK2_H_
NK_CPP_EXTERN_BEGIN


struct NK_SPook2;
typedef struct NK_SPook2 NK_SPook2;


typedef struct NK_SPook2ListenerEvent {

	/**
	 *  @ref NK_SPook2::addListener() 
	 *
	 * @param[in]		SPook		 SPook 
	 * @param[in]		ctx			SPook  @ref NK_SPook2_Create() 
	 *
	 */
	NK_Void
	(*onAdd)(NK_SPook2 *SPook, NK_PVoid ctx);

	/**
	 *  @ref NK_SPook2::dropListener() 
	 *
	 * @param[in]		SPook		 SPook 
	 * @param[in]		ctx			SPook  @ref NK_SPook2_Create() 
	 *
	 */
	NK_Void
	(*onDrop)(NK_SPook2 *SPook, NK_PVoid ctx);

	/**
	 * 
	 * 
	 *
	 * @param[in]		SPook		 SPook 
	 * @param[in]		ctx			SPook  @ref NK_SPook2_Create() 
	 * @param[in]		msg			
	 * @param[in]		len		
	 *
	 * @return
	 *  -1
	 *  0
	 *  @ref msg_len @ref onEventLoop 
	 *
	 */
	NK_SSize
	(*onProbe)(NK_SPook2 *SPook, NK_PVoid ctx, NK_PByte msg, NK_Size len);

	/**
	 * 
	 * 
	 *
	 * @param[in]		SPook		 SPook 
	 * @param[in]		ctx			SPook  @ref NK_SPook2_Create() 
	 * @param[in]		Thread		 @ref NK_Thread::suspend()  NK_Thread::terminate() 
	 * @param[in]		ConnTCP		 TCP 
	 *
	 *
	 */
	NK_Void
	(*onEventLoop)(NK_SPook2 *SPook, NK_PVoid ctx, NK_Thread *Thread, NK_SockTCP *ConnTCP);


	/**
	 * @brief
	 *  
	 */
	NK_PVoid ctx;

} NK_SPook2ListenerEvent;


struct NK_SPook2 {
#define NK_This struct NK_SPook2 *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * 
	 */
	NK_SockTCP *AcceptTCP;

	/**
	 * 
	 *
	 */
	NK_UInt16
	(*port)(NK_This);

	/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param port [in]
	 *  
	 *
	 * @return
	 *   0 -1
	 *
	 */
	NK_Int
	(*reset)(NK_This, NK_UInt16 port);

	/**
	 * 
	 */
	NK_Int
	(*addListener)(NK_This, NK_PChar name, NK_SPook2ListenerEvent *Event);

	/**
	 * 
	 */
	NK_Int
	(*dropListener)(NK_This, NK_PChar name);

	NK_Int
	(*listSet)(NK_This, NK_Boolean black_white);

	NK_Int
	(*listAdd)(NK_This, NK_PChar ipv4);

	NK_Int
	(*listDrop)(NK_This, NK_PChar ipv4);

	NK_Int
	(*listEmpty)(NK_This);

#undef NK_This
};

/**
 *  SPook 
 *
 */
NK_API NK_SPook2 *
NK_SPook2_Create(NK_Allocator *Alloctr, NK_UInt16 port, NK_Size backlog);

/**
 *  SPook 
 *
 */
NK_API NK_Int
NK_SPook2_Free(NK_SPook2 **SPook);


NK_CPP_EXTERN_END
#endif /* NK_EMB_SPOOK2_H_ */
