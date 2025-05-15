/**
 *
 */

#include <NkUtils/allocator.h>
#include <NkEmbedded/stdlib.h>


#if !defined(NK_SLIDE_QUEUE_H_)
#define NK_SLIDE_QUEUE_H_
NK_CPP_EXTERN_BEGIN


/**
 * SlideQ 
 */
struct Nk_SlideQWriter;
typedef struct Nk_SlideQWriter NK_SlideQWriter;

/**
 * SlideQ 
 */
struct Nk_SlideQReader;
typedef struct Nk_SlideQReader NK_SlideQReader;


/**
 * SlideQ 
 *
 */
typedef struct Nk_SlideQ {
#define NK_This struct Nk_SlideQ *const

	/**
	 * 
	 *
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 * @details
	 *   KB/s
	 *
	 * @return
	 *  
	 */
	NK_Size
	(*speed)(NK_This);


	/**
	 * @brief
	 *  
	 */
	NK_Void
	(*empty)(NK_This);

	/**
	 * 
	 *
	 * @return	 Nil
	 */
	NK_SlideQWriter *
	(*getWriter)(NK_This, NK_Size size, NK_Boolean seekable, NK_UInt64 timestamp, NK_Boolean block);

	/**
	 * 
	 *
	 * @return	 0 -1
	 */
	NK_Int
	(*releaseWriter)(NK_This, NK_SlideQWriter **Writer_r);

	/**
	 * 
	 *
	 * @return	 Nil
	 */
	NK_SlideQReader *
	(*getReader)(NK_This);

	/**
	 * 
	 *
	 * @return	 0 -1
	 */
	NK_Int
	(*releaseReader)(NK_This, NK_SlideQReader **Reader_r);


	/**
	 * @brief
	 *  
	 * @details
	 *   @ref NK_SlideQWriter \n
	 *   @ref getWriter()  seekable \n
	 *
	 * @return
	 *  kB/s
	 */
	NK_Size
	(*kBytesPS)(NK_This);

	/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @return
	 *  
	 */
	NK_UInt64
	(*latestTimestamp)(NK_This);


#undef NK_This
} NK_SlideQ;

/**
 * @brief
 *  
 *
 * @param Alloctr [in]
 *  
 * @param maxSeekable [in]
 *  
 * @param maxReaders [in]
 *  
 *
 * @return
 *   Nil
 */
NK_API NK_SlideQ *
NK_SlideQ_CreateV2(NK_Allocator *Alloctr, NK_UInt32 maxSeekable, NK_UInt32 maxReaders);

/**
 * @macro
 *  
 */
#define NK_SlideQ_Create(__Alloctr, __maxFrams, __maxSeekable, ___maxReaders) NK_SlideQ_CreateV2(__Alloctr, __maxSeekable, ___maxReaders)

/**
 * 
 *
 * @param[in]		Queue_r							
 *
 * @return 		 0 @ref Queue_r  Nil -1
 */
NK_API NK_Int
NK_SlideQ_Free(NK_SlideQ **Queue_r);


/**
 * SlideQ 
 *
 */
struct Nk_SlideQWriter {
#define NK_This struct Nk_SlideQWriter *const

	/**
	 * 
	 *  @ref NK_SlideQ::getWriter() 
	 *
	 */
	NK_Int
	(*write)(NK_This, NK_PVoid data, NK_Size len);

#undef NK_This
};


/**
 * SlideQ 
 *
 */
struct Nk_SlideQReader {
#define NK_This struct Nk_SlideQReader *const

	/**
	 * 
	 *
	 * @param[in] hUser 
	 *
	 * @retval 0 
	 * @retval -1 
	 *
	 */
	NK_Int
	(*seek)(NK_This);

	/**
	 * \n
	 * \n
	 * \n
	 * dataBuf\n
	 * dataRef\n
	 * 
	 *
	 * @param[out]			data_ref		
	 *
	 * @retval	>0	 @release 
	 * @retval	0	
	 * @retval	-1	
	 *
	 */
	NK_SSize
	(*read)(NK_This, NK_UInt64 *timestamp, NK_PVoid *data_ref);

	/**
	 * \n
	 *  @ref read\n
	 * 
	 *
	 * @param[out]			data_ref		
	 *
	 * @retval	>0	 @release 
	 * @retval	0	
	 * @retval	-1	
	 */
	NK_SSize
	(*peek)(NK_This, NK_UInt64 *timestamp, NK_PVoid *data_ref);

	/**
	 * \n
	 *  @ref read()  @ref peek() 
	 *
	 * @param[in] hUser 
	 *
	 * @retval	0	
	 * @retval	-1	
	 *
	 */
	NK_Int
	(*release)(NK_This, NK_PVoid data);


#undef NK_This
};

/**
 * @brief
 *  
 * @details
 *  \n
 *  \n
 *   @ref quasi_sync\n
 *   @ref quasi_sync  True \n
 *   SlideQ @ref NK_SlideQReader::read() \n
 *   SlideQ  @ref NK_SlideQReader::read() 
 *
 * @param Alloctr [in]
 *  
 * @param quasi_sync [in]
 *   True 
 * @param SlideQ [in]
 *   4  Nil 
 *
 * @return
 *   Nil
 */
NK_API NK_SlideQReader *
NK_SlideQ_Group(NK_Allocator *Alloctr, NK_Boolean quasi_sync, NK_SlideQ *SlideQ, ...);




/**
 * 
 *
 * @param[in]				SlideQ_r		
 *
 * @return		 0 -1
 */
NK_API NK_Int
NK_SlideQ_UnGroup(NK_SlideQReader **SlideQ_r);


/**
 * @macro
 *  
 */
#define NK_SlideQ_CreateCoReader   NK_SlideQ_Group
#define NK_SlideQ_FreeCoReader     NK_SlideQ_UnGroup


NK_CPP_EXTERN_END
#endif /* NK_SLIDE_QUEUE_H_ */

