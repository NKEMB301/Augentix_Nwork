/**
 * 
 * 
 */

#include <NkUtils/object.h>
#include <NkEmbedded/mem_allocator.h>

#ifndef NK_EMBEDDED_FRAME_STATS_H_
#define NK_EMBEDDED_FRAME_STATS_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 *  
 */
#define NK_FRAME_STATS_EVENESS_RANGE_MIN    (0)

/**
 * @macro
 *  
 */
#define NK_FRAME_STATS_EVENESS_RANGE_MAX    (100 * 100)


/**
 * FrameStats 
 */
typedef struct Nk_FrameStats {
#define NK_This struct Nk_FrameStats *const

	/**
	 * \n
	 * 
	 */
	NK_Byte blob[1024 * 2];

#undef NK_This
} NK_FrameStats;

/**
 * @brief
 *   NK_FrameStats 
 */
NK_API NK_Int
NK_FrSts_Init(NK_FrameStats *Stats);

/**
 * @brief
 *   NK_FrameStats 
 */
NK_API NK_Void
NK_FrSts_Destroy(NK_FrameStats *Stats);


/**
 * @brief
 *  
 */
NK_API NK_Void
NK_FrSts_AddupSize(NK_FrameStats *Stats, NK_Size bytes);

/**
 * @brief
 *  
 * @details
 *  \n
 *  
 *
 */
NK_API NK_Void
NK_FrSts_AddupFrame(NK_FrameStats *Stats, NK_Boolean sync);

/**
 * @brief
 *  
 * @details
 *  \n
 *   @ref addupFrame() 
 *
 * @return
 *  
 */
NK_API NK_Size
NK_FrSts_MeanInterval(NK_FrameStats *Stats);


NK_API NK_Size
NK_FrSts_FramesPKS(NK_FrameStats *Stats);

NK_API NK_Size
NK_FrSts_BytesPS(NK_FrameStats *Stats);


#define NK_FrSts_KBytesPS(__Stats)    (NK_FrSts_BytesPS(__Stats) / 1000)

#define NK_FrSts_KBitsPS(__Stats)     (8 * NK_FrSts_KBytesPS(__Stats))


/**
 * @brief
 *
 * @details
 *  \n
 */
NK_API NK_Size
NK_FrSts_Eveness(NK_FrameStats *Stats);


NK_API NK_Size
NK_FrSts_Stability(NK_FrameStats *Stats);


NK_CPP_EXTERN_END
#endif /* NK_EMBEDDED_FRAME_STATS_H_ */

