
#include <NkUtils/types.h>

#if !defined(NK_N1_LICENSE_H_)
# define NK_N1_LICENSE_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 *  
 */
#define NK_LICENSE_VERSION  (3)

/**
 * @macro
 */
#define NK_LICENSE_MAX_SIZE (1024 * 16)

/**
 * @brief
 *  
 */
typedef struct Nk_N1License {

	/**
	 *  SDK 
	 */
	NK_UInt32 version;

	/**
	 * 
	 */
	NK_Char date[128];

	/**
	 * 
	 */
	NK_Char user[128];

	/// 
	struct {

		/// 
		NK_Char keyword[128];

		/// 
		NK_Boolean income;

		/// 
		NK_Boolean outcome;

	} DiscoveryFilter;

	/**
	 *  AllowRJ45\n
	 *  True
	 */
	NK_Boolean allowRJ45;

	/**
	 *  AllowWiFiStation\n
	 *  True
	 */
	NK_Boolean allowWiFiStation;

	/**
	 *  AllowWiFiAP\n
	 *  False
	 */
	NK_Boolean allowWiFiAP;

	/**
	 *  AllowWiFiRepeater\n
	 *  False
	 */
	NK_Boolean allowWiFiRepeater;

	/**
	 *  HasHinet\n
	 *  True
	 */
	NK_Boolean hasHinet;

	/**
	 *  HasRTSP\n
	 *  False
	 */
	NK_Boolean hasRTSP;

	/**
	 *  HasHikvision\n
	 *  False
	 */
	NK_Boolean hasHikvision;

	/**
	 *  HasCorsee\n
	 *  False
	 */
	NK_Boolean hasCorsee;

	/**
	 * 
	 */
	NK_Boolean debugonly;

} NK_N1License;

/**
 * @macro
 *  
 */
#define NK_N1_LICENSE_DUMP(__Lic) \
	do {\
		NK_TermTable Table;\
		NK_TermTbl_BeginDraw(&Table, "License Maker Options", 64, 4);\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Version", "%u", (__Lic)->version);\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Date", "%s", (__Lic)->date);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "User", "%s", (__Lic)->user);\
		NK_TermTbl_PutText(&Table, NK_True, "Discovery Filter");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Keyword", "%s", (__Lic)->DiscoveryFilter.keyword);\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Income", "%s", (__Lic)->DiscoveryFilter.income ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Outcome", "%s", (__Lic)->DiscoveryFilter.outcome ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Allow RJ-45", "%s", (__Lic)->allowRJ45 ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Allow Wi-Fi Station", "%s", (__Lic)->allowWiFiStation ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Allow Wi-Fi AP", "%s", (__Lic)->allowWiFiAP ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Allow Wi-Fi Repeater", "%s", (__Lic)->allowWiFiRepeater ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "With Hinet", "%s", (__Lic)->hasHinet ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "With RTSP", "%s", (__Lic)->hasRTSP ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "With Hikvision", "%s", (__Lic)->hasHikvision ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "With Corsee", "%s", (__Lic)->hasCorsee ? "Yes" : "No");\
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Debug Only", "%s", (__Lic)->debugonly ? "Yes" : "No");\
		NK_TermTbl_EndDraw(&Table);\
	} while (0)

/**
 * @brief
 *  
 */
extern NK_Int
NK_N1License_ParseText(NK_PChar text, NK_N1License *License);

/**
 * @brief
 *  
 */
extern NK_SSize
NK_N1License_ProduceText(NK_N1License *License, NK_PChar text, NK_Size text_max);

/**
 * @brief
 *   N1 
 *
 * @param[in] license
 *  
 *
 * @param[out] License
 *  
 *
 * @retval -1
 *  
 *
 * @retval 0
 *   @ref License 
 *
 */
extern NK_Int
NK_N1License_Parse(NK_PVoid license, NK_N1License *License);

/**
 * @brief
 *   N1 
 */
extern NK_SSize
NK_N1License_Produce(NK_N1License *License, NK_PVoid license, NK_Size license_max);


NK_CPP_EXTERN_END
#endif /* NK_N1_LICENSE_H_ */
