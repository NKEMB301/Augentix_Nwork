/*
 * N1 
 *
 */

#include <stdio.h>
#include <NkUtils/types.h>
#include <NkUtils/log.h>
#include <NkUtils/assert.h>
#include <NkUtils/macro.h>

#ifndef NK_N1_DEF_H_
#define NK_N1_DEF_H_
NK_CPP_EXTERN_BEGIN

#define MEDIA_PROTOCOL_VERSION "1.1.0"

/**
 * @macro
 *  
 */
#define NK_N1_DEV_MAX_MEDIA_CH           (64)

/**
 * @macro
 *  
 */
#define NK_N1_DEV_MAX_MEDIA_CH_STREAM    (4)

/**
 * @macro
 *  
 */
#define NK_N1_DEV_MAX_MEDIA_STREAM_ONCMD (16)

/**
 * @macro
 *  
 */
#define MAX_EXPAND_TITLE 4
/**
 * @macro
 *  32 
 */
#define NK_N1_UINT32_SYM(__n1, __n2, __n3, __n4) (((__n1)<<24)|((__n2)<<16)|((__n3)<<8)|((__n4)<<0))


#define NK_N1_H264_PROFILE_BASELINE (1)
#define NK_N1_H264_PROFILE_MAIN (2)
#define NK_N1_H264_PROFILE_HIGH (3)
/**
 * 
 */
#define NK_N1_PROP_STR_MAX_LEN (128)

/**
 * 
 */
#define NK_N1_PROP_OPT_MAX_ENT (32)

/**
 * @brief 
 */
typedef enum Nk_N1PropType
{

	NK_N1_PROP_TYPE_UNDEF = (-1),

	/**
	 * 
	 */
	NK_N1_PROP_TYPE_BOOL = 0,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_INT,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_INT64,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_ENUM,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_FLOAT,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_STRING,
	/**
	 * 
	 */
	NK_N1_PROP_TYPE_HWADDR,
	/**
	 * IPv4 
	 */
	NK_N1_PROP_TYPE_IPV4,

} NK_N1PropType;


/**
 * 
 */
typedef struct Nk_N1PropBoolean
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_Boolean val;

} NK_N1PropBoolean;

typedef enum Nk_N1CloudSimMode
{
	 NK_N1_CLOUDSIM_MODE_UNDEFINED = -1,
	 NK_N1_CLOUDSIM_MODE_AUTO,
	 NK_N1_CLOUDSIM_MODE_PHYSICAL,
	 NK_N1_CLOUDSIM_MODE_VIRTUAL
} NK_N1CloudSimMode;

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_BOOL_CHECK(NK_N1PropBoolean *(__Prop))
{
	if (NK_True != (__Prop)->val && NK_False != (__Prop)->val) {
		return "Value Error.";
	}
	return NK_Nil;
}

/**
 *  NK_N1PropBoolean 
 * 
 */
static inline NK_Void
NK_N1_PROP_BOOL_DUMP(NK_N1PropBoolean *(__Prop), const NK_PChar val_name)
{
	NK_TermTable Table;
	NK_PChar err = NK_Nil;

	NK_TermTbl_BeginDraw(&Table, "", 32, 4);
	err = NK_N1_PROP_BOOL_CHECK((__Prop));
	if (err) {
		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
	}
	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%s", (__Prop)->val ? "True" : "False");
	NK_TermTbl_EndDraw(&Table);
}

/**
 * @brief 
 */
typedef struct Nk_N1PropInteger
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	/**
	 * 
	 */
	NK_Int32 val;

	/**
	 * \n
	 * 
	 */
	NK_Int32 def;

	/**
	 * \n
	 *  0 \n
	 * 
	 */
	NK_Int min, max;

	/**
	 * \n
	 *  Option  Nil @ref min  @ref max \n
	 * 
	 */
	struct {
		NK_Size entries;
		NK_Int32 opt[NK_N1_PROP_OPT_MAX_ENT];
	} _Option, *Option;

} NK_N1PropInteger;

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_INT_CHECK(NK_N1PropInteger *(__Prop))
{
	NK_Int i = 0;

	if (!(__Prop)->Option) {
		/// 
		if (!(0 == (__Prop)->min && 0 == (__Prop)->max)) {
			if ((__Prop)->min >= (__Prop)->max) {
				return "Range Error.";
			}
			if ((__Prop)->val > (__Prop)->max || (__Prop)->val < (__Prop)->min) {
				return "Value NOT in Range.";
			}
//			if ((__Prop)->def > (__Prop)->max || (__Prop)->def < (__Prop)->min) {
//				return "Default Value NOT in Range.";
//			}
		}
	} else {
		if ((__Prop)->Option->entries > sizeof((__Prop)->Option->opt) / sizeof((__Prop)->Option->opt[0])
				|| !(__Prop)->Option->entries) {

			return "Options Entires Error.";
		}
		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
			if ((__Prop)->Option->opt[i] == (__Prop)->val) {
				break;
			}
		}
		if (i == (__Prop)->Option->entries) {
			return "Value NOT in Options.";
		}
		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
			if ((__Prop)->Option->opt[i] == (__Prop)->def) {
				break;
			}
		}
		if (i == (NK_Int)(__Prop)->Option->entries) {
			return "Default Value NOT in Options.";
		}
	}
	return NK_Nil;
}

/**
 *  NK_N1PropInteger 
 * 
 */
#define NK_N1_PROP_INT_DUMP(__Prop, val_name) \
	do {\
		NK_Int i = 0;\
		NK_TermTable Table;\
		NK_PChar err = NK_Nil;\
		NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property Integer" : (val_name), 32, 4);\
		err = NK_N1_PROP_INT_CHECK((__Prop));\
		if (err) {\
			NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);\
		}\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%d", (__Prop)->val);\
		if (NK_Nil != (__Prop)->Option) {\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%d", (__Prop)->def);\
			NK_TermTbl_PutText(&Table, NK_True, "%-28s", "Options");\
			for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {\
				NK_TermTbl_PutText(&Table, NK_False, "%28d", (__Prop)->Option->opt[i]);\
			}\
		} else {\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Minimum", "%d", (__Prop)->min);\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Maximum", "%d", (__Prop)->max);\
			NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%d", (__Prop)->def);\
		}\
		NK_TermTbl_EndDraw(&Table);\
	} while (0)

/**
 * @brief 
 */
typedef struct Nk_N1PropInt64
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_Int64 val, min, max, def;

	struct {
		NK_Size entries;
		NK_Int64 opt[NK_N1_PROP_OPT_MAX_ENT];
	} _Option, *Option;

} NK_N1PropInt64;

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_INT64_CHECK(NK_N1PropInt64 *(__Prop))
{
        NK_INT i;
	/// 
        if ((__Prop)->Option == NK_Nil){
          if (!(0 == (__Prop)->min && 0 == (__Prop)->max)) {
           if ((__Prop)->min > (__Prop)->max){
              return "Range Error.";
           }
           if ((__Prop)->val > (__Prop)->max || (__Prop)->val < (__Prop)->min){
              return "Value Not In Range.";
           }
//           if ((__Prop)->def > (__Prop)->max || (__Prop)->def < (__Prop)->min){
//             return "Default Value Not In  Range.";
//          }
          }
        }else{
           if ((__Prop)->Option->entries > (sizeof((__Prop)->Option->opt)/sizeof((__Prop)->Option->opt[0]))){
              return "Range error!";
           }
           for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++){
              if ((__Prop)->Option->opt[i] == (__Prop)->val){
                 break;
              }
           }
           if (i == (__Prop)->Option->entries){
              return "Value Not In Options.";
           }

           for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++){
              if ((__Prop)->Option->opt[i] == (__Prop)->def){
                 break;
              }
           }
           if (i == (__Prop)->Option->entries){
              return "Default Value Not In Options.";
           }
        }

	return NK_Nil;
}

/**
 *  NK_N1PropInteger 
 * 
 */
static inline NK_Void
NK_N1_PROP_INT64_DUMP(NK_N1PropInt64 *(__Prop), const NK_PChar val_name)
{
//	NK_Int i = 0;
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property Int64" : (val_name), 32, 4);
//
//	err = NK_N1_PROP_INT64_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%lld", (__Prop)->val);
//	if (NK_Nil != (__Prop)->Option) {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%lld", (__Prop)->def);
//		NK_TermTbl_PutText(&Table, NK_True, "%-28s", "Options");
//		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
//			NK_TermTbl_PutText(&Table, NK_False, "%28lld", (__Prop)->Option->opt[i]);
//		}
//	} else {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Minimum", "%lld", (__Prop)->min);
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Maximum", "%lld", (__Prop)->max);
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%lld", (__Prop)->def);
//	}
//	NK_TermTbl_EndDraw(&Table);
}

/**
 * @brief 
 *
 * \n
 * \n
 * 
 */
typedef struct Nk_N1PropEnum
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	/**
	 * 
	 */
	NK_UInt32 val, def;

	struct {
		/**
		 * 
		 */
		NK_Size entries;
		/**
		 * 
		 */
		NK_UInt32 opt[NK_N1_PROP_OPT_MAX_ENT];
		/**
		 * 
		 */
		NK_PChar str[NK_N1_PROP_OPT_MAX_ENT];

	} _Option, *Option;

} NK_N1PropEnum;

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_ENUM_CHECK(NK_N1PropEnum *(__Prop))
{
	NK_Int i = 0;;
	/// 
	if (!(__Prop)->Option) {
		return "Option NULL";
	}else{
		if (!((__Prop)->Option->entries > 0
				&& (__Prop)->Option->entries < (sizeof((__Prop)->Option->opt)/sizeof((__Prop)->Option->opt[0])))) {
			return "Option Range Error.";
		}
		/// 
		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
			if (!(__Prop)->Option->str[i]) {
				return "Option Text Error.";
			}
		}
		/// 
		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++) {
			if ((__Prop)->Option->opt[i] == (__Prop)->val) {
				break;
			}
		}
		if (i == (__Prop)->Option->entries) {
			return "Value Not In Options.";
		}
	}
	return NK_Nil;
}
/**
 *  NK_N1PropEnum 
 * 
 */
static inline NK_Void
NK_N1_PROP_ENUM_DUMP(NK_N1PropEnum *(__Prop), const NK_PChar val_name)
{
//	NK_Int i = 0;
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property Enum" : (val_name), 32, 4);
//
//	err = NK_N1_PROP_ENUM_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%u", (__Prop)->val);
//	if (NK_Nil != (__Prop)->Option) {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%u", (__Prop)->def);
//		NK_TermTbl_PutText(&Table, NK_True, "%-28s", "Options");
//		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
//			NK_TermTbl_PutText(&Table, NK_False, "%u: %s",
//					(__Prop)->Option->opt[i], (__Prop)->Option->str[i]);
//		}
//	}
//	NK_TermTbl_EndDraw(&Table);
}

/**
 * @brief 
 */
typedef struct Nk_N1PropFloat
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_DFloat val, min, max, def;

	struct {
		NK_Size entries;
		NK_DFloat opt[NK_N1_PROP_OPT_MAX_ENT];
	} _Option, *Option;

} NK_N1PropFloat;

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_FLOAT_CHECK(NK_N1PropFloat *(__Prop))
{
        NK_INT i;
	/// 
        if ((__Prop)->Option == NK_Nil) {
          if (!(0 == (__Prop)->min && 0 == (__Prop)->max)) {
           if ((__Prop)->min > (__Prop)->max) {
              return "Range error.";
           }
           if ((__Prop)->val > (__Prop)->max || (__Prop)->val < (__Prop)->min) {
              return "Value Not In Range.";
           }
//           if ((__Prop)->def > (__Prop)->max || (__Prop)->def < (__Prop)->min) {
//              return "DefValue Not In Range.";
//          }
          }
        }else{
           if ((__Prop)->Option->entries > (sizeof((__Prop)->Option->opt)/sizeof((__Prop)->Option->opt[0]))) {
              return  "Range Error.";
           }
           for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++) {
              if ((__Prop)->Option->opt[i] == (__Prop)->val) {
                 break;
              }
           }
           if (i == (__Prop)->Option->entries) {
              return "Value Not In Options.";
           }

           for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++) {
              if ((__Prop)->Option->opt[i] == (__Prop)->def) {
                 break;
              }
           }
           if (i == (__Prop)->Option->entries) {
              return "Default Value Not In Options.";
           }
        }
	return NK_Nil;
}

/**
 *  NK_N1PropEnum 
 * 
 */
static inline
NK_Void NK_N1_PROP_FLOAT_DUMP(NK_N1PropFloat *(__Prop), const NK_PChar val_name)
{
//	NK_Int i = 0;
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property Float" : (val_name), 32, 4);
//
//	err = NK_N1_PROP_FLOAT_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%.5f", (__Prop)->val);
//	if (NK_Nil != (__Prop)->Option) {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%.5f", (__Prop)->def);
//		NK_TermTbl_PutText(&Table, NK_True, "%-28s", "Options");
//		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; ++i) {
//			NK_TermTbl_PutText(&Table, NK_False, "%22.5f", (__Prop)->Option->opt[i]);
//		}
//	} else {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Minimum", "%.5f", (__Prop)->min);
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Maximum", "%.5f", (__Prop)->max);
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%.5f", (__Prop)->def);
//	}
//	NK_TermTbl_EndDraw(&Table);
}

/**
 * 
 */
typedef struct Nk_N1PropString
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_Char val[NK_N1_PROP_STR_MAX_LEN + 1], def[NK_N1_PROP_STR_MAX_LEN + 1];

	/**
	 *  @ref NK_N1_PROP_STR_MAX_LEN
	 * 
	 */
	NK_Size max_len;

	/**
	 *  NK_N1PropInteger::Option
	 */
	struct {
		NK_Size entries;
		NK_PChar opt[NK_N1_PROP_OPT_MAX_ENT];
	} _Option, *Option;

} NK_N1PropString;

/**
 * 
 */
#define NK_N1_PROP_STR_SET(__Prop, __str) \
	do{\
		NK_Int i = 0;\
		if (NK_Nil != (__str)) {\
			if (NK_Nil != (__Prop)->Option) {\
				/** */\
				for (i = 0; i < (__Prop)->Option->entries; ++i) {\
					if (NK_Nil != (__Prop)->Option->opt[i] && NK_STRCMP((__Prop)->Option->opt[i], (__str))) {\
						(__Prop)->max_len = 0;\
						snprintf((__Prop)->val, sizeof((__Prop)->val), "%s", (__str));\
					}\
				}\
			} else {\
				snprintf((__Prop)->val, 0 == (__Prop)->max_len ? sizeof((__Prop)->val) : (__Prop)->max_len, "%s", (__str));\
			}\
		}\
	} while(0)

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_STR_CHECK(NK_N1PropString *(__Prop))
{
        NK_INT i;
	/// 
        if ((__Prop)->max_len < 0) {
           return "String Length Value Error.";
        }
        if ((__Prop)->max_len < strlen((__Prop)->val)) {
           return "Value String Length Error.";
        }
        if ((__Prop)->max_len < strlen((__Prop)->def)) {
           return "Default String Length Error.";
        }

        if ((__Prop)->Option->entries > (sizeof((__Prop)->Option->opt)/sizeof((__Prop)->Option->opt[0]))) {
           return "Range Error.";
        }

        for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++) {
           if (strlen((__Prop)->Option->opt[i]) <= (__Prop)->max_len) {
              if (strcmp((__Prop)->Option->opt[i], (__Prop)->val) == 0) {
                 break;
              }
           }
           else{
              return "Value String Length Error.";
           }
        }

        if (i == (__Prop)->Option->entries) {
           return "Value Not In Options.";
        }

        for (i = 0;i < (NK_Int)(__Prop)->Option->entries; i++) {
           if (strlen((__Prop)->Option->opt[i]) <= (__Prop)->max_len) {
              if (strcmp((__Prop)->Option->opt[i], (__Prop)->def) == 0) {
                 break;
              }
           }
           else{
              return "Defaule Value String Length Error.";
           }
        }
        if (i == (__Prop)->Option->entries) {
           if (i == (__Prop)->Option->entries) {
              return "Default Value Not In Options.";
           }
        }

	return NK_Nil;
}

/**
 *  NK_N1PropEnum 
 * 
 */
static inline
NK_Void NK_N1_PROP_STRING_DUMP(NK_N1PropString *(__Prop), const NK_PChar val_name)
{
//	NK_Int i;
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property String" : (val_name), 32, 4);
//	/// 
//	err = NK_N1_PROP_STR_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%s", (__Prop)->val);
//	if ((__Prop)->Option != NK_Nil) {
//		NK_TermTbl_PutKeyValue(&Table, NK_True, "Default", "%s", (__Prop)->def);
//		NK_TermTbl_PutText(&Table, NK_True, "%s", "Options");
//		for (i = 0; i < (NK_Int)(__Prop)->Option->entries; i++) {
//			NK_TermTbl_PutText(&Table, NK_False, "%s", (__Prop)->Option->opt[i]);
//		}
//	}
//	NK_TermTbl_EndDraw(&Table);
}

/**
 * @brief 
 */
typedef struct Nk_N1PropHwAddr
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_UInt8 val[6];

} NK_N1PropHwAddr;

/**
 *  HW 
 */
#define NK_N1_PROP_HWADDR_SET(__Prop, __hw0, __hw1, __hw2, __hw3, __hw4, __hw5) \
	do{\
		(__Prop)->val[0] = (NK_UInt32)(__hw0);\
		(__Prop)->val[1] = (NK_UInt32)(__hw1);\
		(__Prop)->val[2] = (NK_UInt32)(__hw2);\
		(__Prop)->val[3] = (NK_UInt32)(__hw3);\
		(__Prop)->val[4] = (NK_UInt32)(__hw4);\
		(__Prop)->val[5] = (NK_UInt32)(__hw5);\
	} while(0)

/**
 *  HW 
 */
#define NK_N1_PROP_HWADDR_ATON(__Prop, __hw_text) \
	do{\
		NK_Size len = strlen(__hw_text);\
		NK_Char *chr, ch;\
		NK_Int i = 0, ii = 0;\
		for (i = 0; i < 6; ++i) {\
			chr = __hw_text + i * 3;\
			if (chr < (__hw_text) + len) {\
				for (ii = 0; ii < 2; ++ii) {\
					if ((chr[ii] >= '0' && chr[ii] <= '9') \
							|| (chr[ii] >= 'a' && chr[ii] <= 'f') \
							|| (chr[ii] >= 'A' && chr[ii] <= 'F')) {\
						if (chr[ii] >= 'a' && chr[ii] <= 'f') ch = chr[ii] - 'a' + 10;\
						else if (chr[ii] >= 'A' && chr[ii] <= 'F') ch = chr[ii] - 'A' + 10;\
						else if (chr[ii] >= '0' && chr[ii] <= '9') ch = chr[ii] - '0';\
						else ch = 0;\
						\
						if (0 == ii) {\
							(__Prop)->val[i] = (ch << 4);\
						} else {\
							(__Prop)->val[i] |= ch;\
						}\
					}\
				}\
			}\
		}\
	} while(0);

/**
 * HW 
 */
#define NK_N1_PROP_HWADDR_NTOA(__Prop, __text, __size) \
	snprintf(__text, (__size), "%02x:%02x:%02x:%02x:%02x:%02x",\
		(NK_UInt32)((__Prop)->val[0]),\
		(NK_UInt32)((__Prop)->val[1]),\
		(NK_UInt32)((__Prop)->val[2]),\
		(NK_UInt32)((__Prop)->val[3]),\
		(NK_UInt32)((__Prop)->val[4]),\
		(NK_UInt32)((__Prop)->val[5]))

#define NK_N1_PROP_HWADDR_STR NK_N1_PROP_HWADDR_NTOA

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_HWADDR_CHECK(NK_N1PropHwAddr *(__Prop))
{
	if ((0 == (__Prop)->val[0] && 0 == (__Prop)->val[1]
			&& 0 == (__Prop)->val[2] && 0 == (__Prop)->val[3]
			&& 0 == (__Prop)->val[4] && 0 == (__Prop)->val[5])
			|| (0xff == (__Prop)->val[0] && 0xff == (__Prop)->val[1]
					&& 0xff == (__Prop)->val[2] && 0xff == (__Prop)->val[3]
					&& 0xff == (__Prop)->val[4] && 0xff == (__Prop)->val[5])) {
		return "Ivalid Address.";
	}
	return NK_Nil;
}

/**
 *  NK_N1PropHwAddr 
 * 
 */
static inline NK_Void
NK_N1_PROP_HWADDR_DUMP(NK_N1PropHwAddr *(__Prop), const NK_PChar val_name)
{
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//	NK_Char text[32];
//
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property Hardware Address" : (val_name), 64, 4);
//	err = NK_N1_PROP_HWADDR_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_N1_PROP_HWADDR_NTOA((__Prop), text, sizeof(text));
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%s", text);
//	NK_TermTbl_EndDraw(&Table);
}


/**
 * @brief IPv4 
 */
typedef struct Nk_N1PropIPv4
{
	/**
	 * 
	 */
	NK_Boolean read_only;

	/**
	 * 
	 */
	NK_N1PropType type;

	NK_UInt8 val[4];

} NK_N1PropIPv4;

/**
 *  IPv4 
 */
#define NK_N1_PROP_IPV4_SET(__Prop, __ip0, __ip1, __ip2, __ip3) \
	do{\
		(__Prop)->val[0] = (NK_UInt32)(__ip0);\
		(__Prop)->val[1] = (NK_UInt32)(__ip1);\
		(__Prop)->val[2] = (NK_UInt32)(__ip2);\
		(__Prop)->val[3] = (NK_UInt32)(__ip3);\
	} while(0)

/**
 *  IPv4 
 */
#define NK_N1_PROP_IPV4_ATON(__Prop, __ipv4_text) \
	do{\
		NK_Char *ip0, *ip1, *ip2, *ip3;\
		ip0 = __ipv4_text;\
		if (NK_Nil != ip0) {\
			ip1 = strchr(ip0, '.');\
			if (NK_Nil != ip1++) {\
				ip2 = strchr(ip1, '.');\
				if (NK_Nil != ip2++) {\
					ip3 = strchr(ip2, '.');\
					if (NK_Nil != ip3++) {\
						(__Prop)->val[0] = atoi(ip0);\
						(__Prop)->val[1] = atoi(ip1);\
						(__Prop)->val[2] = atoi(ip2);\
						(__Prop)->val[3] = atoi(ip3);\
					}\
				}\
			}\
		}\
	} while(0);


/**
 * IPv4 
 */
#define NK_N1_PROP_IPV4_NTOA(__Prop, __text, __size) \
	snprintf(__text, (__size), "%d.%d.%d.%d",\
		(NK_Int)((__Prop)->val[0]),\
		(NK_Int)((__Prop)->val[1]),\
		(NK_Int)((__Prop)->val[2]),\
		(NK_Int)((__Prop)->val[3]))

#define NK_N1_PROP_IPV4_STR NK_N1_PROP_IPV4_NTOA

/**
 * 
 */
static inline NK_PChar
NK_N1_PROP_IPV4_CHECK(NK_N1PropIPv4 *(__Prop))
{
	if (0 == (__Prop)->val[0] && 0 == (__Prop)->val[1]
			&& 0 == (__Prop)->val[2] && 0 == (__Prop)->val[3]) {
		return "Ivalid Address.";
	}
	return NK_Nil;
}

/**
 *  NK_N1PropIPv4 
 * 
 */
static inline NK_Void
NK_N1_PROP_IPV4_DUMP(NK_N1PropIPv4 *(__Prop), const NK_PChar val_name)
{
//	NK_TermTable Table;
//	NK_PChar err = NK_Nil;
//
//	NK_TermTbl_BeginDraw(&Table, !(val_name) ? "N1 Property IPv4" : (val_name), 32, 4);
//	err = NK_N1_PROP_IPV4_CHECK((__Prop));
//	if (err) {
//		NK_TermTbl_PutText(&Table, NK_True, "Error: %s", err);
//	}
//	NK_TermTbl_PutKeyValue(&Table, NK_True, "Value", "%d.%d.%d.%d",
//			(__Prop)->val[0], (__Prop)->val[1], (__Prop)->val[2], (__Prop)->val[3]);
//	NK_TermTbl_EndDraw(&Table);
}

/**
 * 
 */
typedef struct Nk_N1Property
{
	union {

		struct {

			/**
			 * 
			 */
			NK_Boolean read_only;

			/**
			 * 
			 */
			NK_N1PropType type;
		};

		NK_N1PropBoolean Boolean;
		NK_N1PropInteger Integer;
		NK_N1PropInt64 Integer64;
		NK_N1PropEnum Enum;
		NK_N1PropFloat Float;
		NK_N1PropString String;
		NK_N1PropHwAddr HwAddr;
		NK_N1PropIPv4 IPv4;
	};

} NK_N1Property;

/**
 * 
 */
#define NK_N1_PROP_CHECK(__Prop) \
	((NK_N1_PROP_TYPE_BOOL == (__Prop)->type) \
	 ? NK_N1_PROP_BOOL_CHECK(&(__Prop)->Boolean) \
			:(NK_N1_PROP_TYPE_INT == (__Prop)->type) \
			 ?  NK_N1_PROP_INT_CHECK(&(__Prop)->Integer) \
					 :(NK_N1_PROP_TYPE_INT64 == (__Prop)->type) \
					  ? NK_N1_PROP_INT64_CHECK(&(__Prop)->Integer64) \
							  :(NK_N1_PROP_TYPE_ENUM == (__Prop)->type) \
							   ? NK_N1_PROP_ENUM_CHECK(&(__Prop)->Enum) \
									   :(NK_N1_PROP_TYPE_FLOAT == (__Prop)->type) \
										? NK_N1_PROP_FLOAT_CHECK(&(__Prop)->Float) \
												:(NK_N1_PROP_TYPE_STRING == (__Prop)->type) \
												 ? NK_N1_PROP_STRING_CHECK(&(__Prop)->String) \
														 :(NK_N1_PROP_TYPE_HWADDR == (__Prop)->type) \
														  ? NK_N1_PROP_HWADDR_CHECK(&(__Prop)->HwAddr) \
																  :(NK_N1_PROP_TYPE_IPV4 == (__Prop)->type) \
																   ? NK_N1_PROP_IPV4_CHECK(&(__Prop)->IPv4) \
																		   : "Invalid Property.")

/**
 *  NK_N1PropSet 
 * 
 */
#define NK_N1_PROP_DUMP(__Prop, __val_name) \
	do{\
		if (NK_N1_PROP_TYPE_BOOL == (__Prop)->type) {\
			NK_N1_PROP_BOOL_DUMP(&(__Prop)->Boolean, __val_name);\
		} else if (NK_N1_PROP_TYPE_INT == (__Prop)->type) {\
			NK_N1_PROP_INT_DUMP(&(__Prop)->Integer, __val_name);\
		} else if (NK_N1_PROP_TYPE_INT64 == (__Prop)->type) {\
			NK_N1_PROP_INT64_DUMP(&(__Prop)->Integer64, __val_name);\
		} else if (NK_N1_PROP_TYPE_ENUM == (__Prop)->type) {\
			NK_N1_PROP_ENUM_DUMP(&(__Prop)->Enum, __val_name);\
		} else if (NK_N1_PROP_TYPE_FLOAT == (__Prop)->type) {\
			NK_N1_PROP_FLOAT_DUMP(&(__Prop)->Float, __val_name);\
		} else if (NK_N1_PROP_TYPE_STRING == (__Prop)->type) {\
			NK_N1_PROP_STRING_DUMP(&(__Prop)->String, __val_name);\
		} else if (NK_N1_PROP_TYPE_HWADDR == (__Prop)->type) {\
			NK_N1_PROP_HWADDR_DUMP(&(__Prop)->HwAddr, __val_name);\
		} else if (NK_N1_PROP_TYPE_IPV4 == (__Prop)->type) {\
			NK_N1_PROP_IPV4_DUMP(&(__Prop)->IPv4, __val_name);\
		}\
	} while (0)

/**
 * 
 */
#define NK_N1_PROP_ADD_OPT(__Prop, __val) \
	do{\
		if (!(__Prop)->Option){\
			(__Prop)->Option = &((__Prop)->_Option);\
			(__Prop)->Option->entries = 0;\
			(__Prop)->Option->opt[(__Prop)->Option->entries++] = (__val);\
		}\
		if ((__Prop)->Option->entries >= NK_N1_PROP_OPT_MAX_ENT){\
		/*  */\
			break;\
		}\
		NK_Size size;\
		for(size = 0; size < (__Prop)->Option->entries; size++)\
		{\
			/*  */\
			if(__val == (__Prop)->Option->opt[size])\
			{\
				break;\
			}else{\
				if(size == (__Prop)->Option->entries - 1)\
				{\
					(__Prop)->Option->opt[(__Prop)->Option->entries++] = (__val);\
				}\
            }\
		}\
	} while (0)

/**
 * 
 */
#define NK_N1_PROP_ADD_ENUM(__Prop, __type, __opt) \
	do{\
		NK_Size opt_entries = NK_Nil != (__Prop)->Option ? (__Prop)->Option->entries : 0;\
		NK_N1_PROP_ADD_OPT(__Prop, __opt);\
		if (opt_entries + 1 == (__Prop)->Option->entries)\
			(__Prop)->Option->str[(__Prop)->Option->entries - 1] = NK_ENUM_MAP(__type, __opt);\
	} while(0)


/**
 * 
 */
#define NK_ENUM_UNDEFINED ""

/**
 * 
 * 
 * 
 */
#define DECLARE_NK_ENUM_MAP(__type)  NK_PChar NK_Enum_Map##__type(NK_##__type enm)

/**
 * 
 */
#define DECLARE_NK_ENUM_UNMAP(__type)  NK_##__type NK_Enum_Unmap##__type(NK_PChar text)


/**
 * 
 */
#define NK_ENUM_MAP(__type, __enm) NK_Enum_Map##__type(__enm)

/**
 * 
 */
#define NK_ENUM_UNMAP(__type, __text) NK_Enum_Unmap##__type(__text)


/**
 * 
 */
#define NK_N1_IMG_SZ(__width, __height) ((NK_ALIGN_BIG_END(__width, 2) * 10000) + NK_ALIGN_BIG_END(__height, 2))
#define NK_N1_IMG_SZ_UNDEF      NK_N1_IMG_SZ(0, 0)
#define NK_N1_IMG_SZ_160X90     NK_N1_IMG_SZ(160, 90)
#define NK_N1_IMG_SZ_160X120    NK_N1_IMG_SZ(160, 120)
#define NK_N1_IMG_SZ_172X144    NK_N1_IMG_SZ(172, 144)
#define NK_N1_IMG_SZ_320X180    NK_N1_IMG_SZ(320, 180)
#define NK_N1_IMG_SZ_320X240    NK_N1_IMG_SZ(320, 240)
#define NK_N1_IMG_SZ_352X240    NK_N1_IMG_SZ(352, 240)
#define NK_N1_IMG_SZ_352X288    NK_N1_IMG_SZ(352, 288)
#define NK_N1_IMG_SZ_360X240    NK_N1_IMG_SZ(360, 240)
#define NK_N1_IMG_SZ_360X288    NK_N1_IMG_SZ(360, 288)
#define NK_N1_IMG_SZ_360X360    NK_N1_IMG_SZ(360, 360)
#define NK_N1_IMG_SZ_480X270    NK_N1_IMG_SZ(480, 270)
#define NK_N1_IMG_SZ_480X360    NK_N1_IMG_SZ(480, 360)
#define NK_N1_IMG_SZ_480X480    NK_N1_IMG_SZ(480, 480)
#define NK_N1_IMG_SZ_528X384    NK_N1_IMG_SZ(528, 384)
#define NK_N1_IMG_SZ_640X360    NK_N1_IMG_SZ(640, 360)
#define NK_N1_IMG_SZ_640X480    NK_N1_IMG_SZ(640, 480)
#define NK_N1_IMG_SZ_640X640    NK_N1_IMG_SZ(640, 640)
#define NK_N1_IMG_SZ_640X720    NK_N1_IMG_SZ(640, 720)
#define NK_N1_IMG_SZ_704X240    NK_N1_IMG_SZ(704, 240)
#define NK_N1_IMG_SZ_704X288    NK_N1_IMG_SZ(704, 288)
#define NK_N1_IMG_SZ_704X480    NK_N1_IMG_SZ(704, 480)
#define NK_N1_IMG_SZ_704X576    NK_N1_IMG_SZ(704, 576)
#define NK_N1_IMG_SZ_720X240    NK_N1_IMG_SZ(720, 240)
#define NK_N1_IMG_SZ_720X288    NK_N1_IMG_SZ(720, 288)
#define NK_N1_IMG_SZ_720X480    NK_N1_IMG_SZ(720, 480)
#define NK_N1_IMG_SZ_720X576    NK_N1_IMG_SZ(720, 576)
#define NK_N1_IMG_SZ_720X720    NK_N1_IMG_SZ(720, 720)
#define NK_N1_IMG_SZ_800X448    NK_N1_IMG_SZ(800, 448)
#define NK_N1_IMG_SZ_800X600    NK_N1_IMG_SZ(800, 600)
#define NK_N1_IMG_SZ_800X800    NK_N1_IMG_SZ(800, 800)
#define NK_N1_IMG_SZ_800X896    NK_N1_IMG_SZ(800, 896)
#define NK_N1_IMG_SZ_960X480    NK_N1_IMG_SZ(960, 480)
#define NK_N1_IMG_SZ_960X576    NK_N1_IMG_SZ(960, 576)
#define NK_N1_IMG_SZ_960X960    NK_N1_IMG_SZ(960, 960)
#define NK_N1_IMG_SZ_1280X448   NK_N1_IMG_SZ(1280, 448)
#define NK_N1_IMG_SZ_1280X720   NK_N1_IMG_SZ(1280, 720)
#define NK_N1_IMG_SZ_1280X960   NK_N1_IMG_SZ(1280, 960)
#define NK_N1_IMG_SZ_1280X1024  NK_N1_IMG_SZ(1280, 1024)
#define NK_N1_IMG_SZ_1056X1056  NK_N1_IMG_SZ(1280, 1024)
#define NK_N1_IMG_SZ_1536X1536  NK_N1_IMG_SZ(1536, 1536)
#define NK_N1_IMG_SZ_1600X448   NK_N1_IMG_SZ(1600, 448)
#define NK_N1_IMG_SZ_1600X900   NK_N1_IMG_SZ(1600, 900)
#define NK_N1_IMG_SZ_1600X1200  NK_N1_IMG_SZ(1600, 1200)
#define NK_N1_IMG_SZ_1920X1080  NK_N1_IMG_SZ(1920, 1080)
#define NK_N1_IMG_SZ_1920X2160  NK_N1_IMG_SZ(1920, 2160)
#define NK_N1_IMG_SZ_2048X1512  NK_N1_IMG_SZ(2048, 1512)
#define NK_N1_IMG_SZ_2048X1520  NK_N1_IMG_SZ(2048, 1520)
#define NK_N1_IMG_SZ_2048X1536  NK_N1_IMG_SZ(2048, 1536)
#define NK_N1_IMG_SZ_2304X1296  NK_N1_IMG_SZ(2304, 1296)
#define NK_N1_IMG_SZ_2304X1728  NK_N1_IMG_SZ(2304, 1728)
#define NK_N1_IMG_SZ_2304X2592  NK_N1_IMG_SZ(2304, 2592)
#define NK_N1_IMG_SZ_2560X1440  NK_N1_IMG_SZ(2560, 1440)
#define NK_N1_IMG_SZ_2560X1920  NK_N1_IMG_SZ(2560, 1920)
#define NK_N1_IMG_SZ_2592X1520  NK_N1_IMG_SZ(2592, 1520)
#define NK_N1_IMG_SZ_2592X1944  NK_N1_IMG_SZ(2592, 1944)
#define NK_N1_IMG_SZ_2688X1512  NK_N1_IMG_SZ(2688, 1512)
#define NK_N1_IMG_SZ_2688X1520  NK_N1_IMG_SZ(2688, 1520)
#define NK_N1_IMG_SZ_2880X1620  NK_N1_IMG_SZ(2880, 1620)
#define NK_N1_IMG_SZ_3072X1080  NK_N1_IMG_SZ(3072, 1080)
#define NK_N1_IMG_SZ_3072X1728  NK_N1_IMG_SZ(3072, 1728)
#define NK_N1_IMG_SZ_3840X1080  NK_N1_IMG_SZ(3840, 1080)
#define NK_N1_IMG_SZ_3840X2160  NK_N1_IMG_SZ(3840, 2160)
#define NK_N1_IMG_SZ_4608X1296  NK_N1_IMG_SZ(4608, 1296)
#define NK_N1_IMG_SZ_4608X2592  NK_N1_IMG_SZ(4608, 2592)
#define NK_N1_IMG_SZ_5120X1440  NK_N1_IMG_SZ(5120, 1440)
#define NK_N1_IMG_SZ_5120X2880  NK_N1_IMG_SZ(5120, 2880)
typedef NK_Size NK_N1ImageSize;

typedef enum Nk_PTZCRUISETYPE
{
	NK_N1_PTZ_CRUISE_NONE = (0),	///
	NK_N1_PTZ_CRUISE_ALLROUND,		///
	NK_N1_PTZ_CRUISE_PRESET,		//
	NK_N1_PTZ_CRUISE_UNDEF,
}NK_PTZCRUISETYPE;

/**
 * 
 *
 */
typedef struct Nk_N1PtzSetup
{
	/**
	* 
	*/
	NK_Boolean bMotionTracking;

	/**
	* 
	*/
	NK_Int		bEnableGuard;				//
	NK_UInt32	nStayTimeSeconds;			// s
	NK_Int		nPresetIndex;				//()
	NK_UInt32 	bitSchedule[7];				//710~12423~0116777215

	/**
	* 
	*/
	NK_PTZCRUISETYPE nCruiseType;
}NK_N1PtzSetup;

typedef enum Nk_RECORDTYPE
{
	NK_N1_RECORD_TYPE_NONE	= (0x0),
	NK_N1_RECORD_TYPE_TIMER	= (1<<0),	////[T]
	NK_N1_RECORD_TYPE_MOTION  = (1<<1),	////[M]
	NK_N1_RECORD_TYPE_ALARM	= (1<<2),	////[A]
	NK_N1_RECORD_TYPE_MANUAL  = (1<<3)	////[R]
}NK_RECORDTYPE;

/**
 * 
 */
typedef struct Nk_N1SectionSlot
{
    NK_Int          enable;			//
    NK_UInt32       nScheduleType;	/////////
    NK_Int          nRecType;		//enRECORDTYPE
    NK_UInt32       chnMask; 		//
    NK_UInt32       nStartTime; 	//,
    NK_UInt32       nStopTime;  	//,
} NK_N1SectionSlot;

typedef struct NK_N1SCANRANGE
{
	NK_Int nChnStart;
	NK_Int nChnEnd;
}NK_N1ScanRange;

typedef enum
{
	NK_N1_WIRELESS_SCANBAND_ALL = (0),
	NK_N1_WIRELESS_SCANBAND_2_4G,
	NK_N1_WIRELESS_SCANBAND_5_8G,
}NK_SCANBANDTYPE;

typedef struct NK_N1LIMITSCAN
{
	NK_SCANBANDTYPE nBandType;
	NK_Int nNumRange;
	NK_N1ScanRange stScanRange[4];
}NK_N1LimitScan;

/**
 * 
 */
typedef struct Nk_N1RecSchedule ////
{
    NK_Int			bEnable; 		/*  */
    NK_N1SectionSlot stSectionSlot[8];//8
}NK_N1RecSchedule;

/**
 * 
 */
#define DEV_MAX_KEYNUM (8)

/**
 * 
 *
 */
typedef enum Nk_N1KeyStatus
{
	NK_N1_DEV_KEY_UNDEF = (-1),
	/**
	 * 
	 */
	NK_N1_DEV_KEY_UP,

	/**
	 * 
	 */
	NK_N1_DEV_KEY_DOWN

} NK_N1KeyStatus;

/**
 * 
 */
typedef struct Nk_N1DeviceKey
{
	/**
	 *  DEV_KEY_NUM
	 */
	NK_Int nKeyNum;

	struct {
		/**
		 * 
		 */
		NK_N1KeyStatus nKeyStatus;

		/**
		 * 
		 */
		NK_Char strKeyName[32];

	}Keys[DEV_MAX_KEYNUM];

}NK_N1DeviceKey;

/**
 * 
 */
typedef enum Nk_N1BitRateCtrlMode
{
	NK_N1_BR_CTRL_MODE_UNDEF = (-1),
	/**
	 * 
	 */
	NK_N1_BR_CTRL_MODE_CBR,

	/**
	 * 
	 */
	NK_N1_BR_CTRL_MODE_VBR,

} NK_N1BitRateCtrlMode;

/**
 * DMP
 */
typedef struct Nk_N1OemDmpToolConfig
{
	NK_Boolean bEnabled;	//
} NK_N1OemDmpToolConfig;

/**
 * 
 */
typedef enum Nk_N1CordonType
{
	NK_N1_CORDON_TYPE_UNDEF = (-1),
	/**
	 * LINE
	 */
	NK_N1_CORDON_TYPE_LINE,

	/**
	 * REGIN
	 */
	NK_N1_CORDON_TYPE_REGIN,

} NK_N1CordonType;

/**
 * 
 */
typedef enum Nk_N1AudioInputMode
{
        NK_N1_AUDIO_INPUT_MODE_UNDEF = (-1),
        /**
         * 
         */
        NK_N1_AUDIO_INPUT_MODE_AUTO,

        NK_N1_AUDIO_INPUT_MODE_LINE,

	    NK_N1_AUDIO_INPUT_MODE_MIC

} NK_N1AudioInputMode;

/**
 * /
 */
typedef struct Nk_N1AudioConfig
{
	NK_UInt32 audioInputGain;	//
	NK_UInt32 audioInputVolume;	//
	NK_UInt32 audioOutputGain;	//
	NK_UInt32 audioOutputVolume;//
	NK_Int audioOutputAlarmVolume;//
} NK_N1AudioConfig;

/**
 * , 7
 */
#define NK_N1_LEDPWM_MAX_SCHEDULES (7)
/**
 * , 4
 */
#define NK_N1_LEDPWM_MAX_CHANNELINFO (4)
/**
 * 
 */
typedef struct Nk_N1LedPwmChannelInfo
{
	NK_UInt32 nType;					//pwm1/2 /3 RGB
	NK_UInt32 nChannel;					//pwm
	NK_UInt32 nNum;						//pwm0-100
	NK_UInt32 nNumMotion;					//pwm0-100
	NK_UInt32 stSchedule[NK_N1_LEDPWM_MAX_SCHEDULES];	//1bit1
} NK_N1LedPwmChannelInfo;

/**
 * 
 */
typedef enum Nk_N1LedPwmProduct
{
    NK_N1_LEDPWM_PRODUCT_MODE_UNDEF = (-1),
    NK_N1_LEDPWM_PRODUCT_MODE_STANDARD,		//
    NK_N1_LEDPWM_PRODUCT_MODE_AUTO,			//
    NK_N1_LEDPWM_PRODUCT_MODE_INTELLIGENT,	//
    NK_N1_LEDPWM_PRODUCT_MODE_AIDIE,		//
    NK_N1_LEDPWM_PRODUCT_MODE_SCHEDULE		//
} NK_N1LedPwmProduct;

/**
 * 
 */
typedef struct Nk_N1LedPwm
{
	NK_Int nProject;			//-1 0 1
	NK_N1PropEnum nProduct;			// @NK_N1LedPwmProduct
	NK_Int nChannelCount;			//pwm011pwm
	NK_Int nInfraredLampSwitch;		//01
	NK_Int nSwitch;				//01
	NK_Int nSwitchDurationSec;		//10-1
	NK_Int nFlashingSwitch;			//01
	NK_Int nDurationSec;			//10
	NK_N1LedPwmChannelInfo stChannelInfo[NK_N1_LEDPWM_MAX_CHANNELINFO];
} NK_N1LedPwm;


/**
 *  NK_N1BitRateCtrlMode 
 */
extern DECLARE_NK_ENUM_MAP(N1BitRateCtrlMode);

/**
 *  NK_N1BitRateCtrlMode 
 */
extern DECLARE_NK_ENUM_UNMAP(N1BitRateCtrlMode);

/**
 *  NK_N1AudioInputMode 
 */
extern DECLARE_NK_ENUM_MAP(N1AudioInputMode);

/**
 *  NK_N1AudioInputMode 
 */
extern DECLARE_NK_ENUM_UNMAP(N1AudioInputMode);

/**
 *  NK_N1CondonType 
 */
extern DECLARE_NK_ENUM_MAP(N1CordonType);

/**
 *  NK_N1CondonType 
 */
extern DECLARE_NK_ENUM_UNMAP(N1CordonType);

/**
 *  N1LedPwmProduct 
 */
extern DECLARE_NK_ENUM_MAP(N1LedPwmProduct);

/**
 *  N1LedPwmProduct 
 */
extern DECLARE_NK_ENUM_UNMAP(N1LedPwmProduct);

/**
 *  NK_N1CloudSimMode 
 */
extern DECLARE_NK_ENUM_MAP(N1CloudSimMode);

/**
 *  NK_N1CloudSimMode 
 */
extern DECLARE_NK_ENUM_UNMAP(N1CloudSimMode);


typedef enum Nk_N1VideoEncCodec
{
	NK_N1_VENC_CODEC_UNDEF = (-1),
	NK_N1_VENC_CODEC_MPEG,
	NK_N1_VENC_CODEC_H264,
	NK_N1_VENC_CODEC_HEVC,
	NK_N1_VENC_CODEC_H264_PLUS,
	NK_N1_VENC_CODEC_HEVC_PLUS,
} NK_N1VideoEncCodec;

/**
 *  Nk_N1VideoEncCodec 
 */
extern DECLARE_NK_ENUM_MAP(N1VideoEncCodec);

/**
 *  Nk_N1VideoEncCodec 
 */
extern DECLARE_NK_ENUM_UNMAP(N1VideoEncCodec);

typedef enum Nk_N1AudioEncCodec
{
	NK_N1_AUDIO_CODEC_UNDEF = (-1),
	NK_N1_AUDIO_CODEC_G711A,
	NK_N1_AUDIO_CODEC_G711U,
	NK_N1_AUDIO_CODEC_AAC,

} NK_N1AudioEncCodec;

/**
 *  Nk_N1AudioEncCodec 
 */
extern DECLARE_NK_ENUM_MAP(N1AudioEncCodec);

/**
 *  Nk_N1AudioEncCodec 
 */
extern DECLARE_NK_ENUM_UNMAP(N1AudioEncCodec);

typedef enum Nk_N1PTZCommand {

	NK_N1_PTZ_CMD_UNDEF			= (-1),

	NK_N1_PTZ_CMD_STOP			= (0),
	NK_N1_PTZ_CMD_CAMERA_PWRON  =(1),
	NK_N1_PTZ_CMD_LIGHT_PWRON       =(2),
	NK_N1_PTZ_CMD_WIPER_PWRON     = (3),
	NK_N1_PTZ_CMD_FAN_PWRON	= (4),
	NK_N1_PTZ_CMD_HEATER_PWRON	= (5),
	NK_N1_PTZ_CMD_AUX_PWRON1	= (6),
	NK_N1_PTZ_CMD_AUX_PWRON2	= (7),

	NK_N1_PTZ_CMD_TILT_UP			= (100),
	NK_N1_PTZ_CMD_TILT_DOWN,

	NK_N1_PTZ_CMD_PAN_LEFT		= (200),
	NK_N1_PTZ_CMD_PAN_RIGHT,
	NK_N1_PTZ_CMD_PAN_AUTO,
	NK_N1_PTZ_CMD_PAN_PRESET,
	NK_N1_PTZ_CMD_PAN_STOP_ALL,

	NK_N1_PTZ_CMD_ZOOM_IN			= (300),
	NK_N1_PTZ_CMD_ZOOM_OUT,

	NK_N1_PTZ_CMD_FOCUS_IN		= (400),
	NK_N1_PTZ_CMD_FOCUS_OUT,

	NK_N1_PTZ_CMD_IRIS_OPEN		= (500),
	NK_N1_PTZ_CMD_IRIS_CLOSE,
	NK_N1_PTZ_CMD_IRIS_ENLARGE,
	NK_N1_PTZ_CMD_IRIS_SHRINK,

	NK_N1_PTZ_CMD_SET_PRESET		= (1000),
	NK_N1_PTZ_CMD_GOTO_PRESET,
	NK_N1_PTZ_CMD_CLEAR_PRESET,
	NK_N1_PTZ_CMD_FILL_PRE_SEQ,		//
	NK_N1_PTZ_CMD_SET_SEQ_DWELL,		//
	NK_N1_PTZ_CMD_RUN_SEQ,			//
	NK_N1_PTZ_CMD_STOP_SEQ,			//
	NK_N1_PTZ_CMD_CLE_PRE_SEQ,		//
	NK_N1_PTZ_CMD_SELF_CHECK,		//
	NK_N1_PTZ_CMD_SELF_CHECK_CENTRE,//
	NK_N1_PTZ_CMD_STEP_LEFT,//
	NK_N1_PTZ_CMD_STEP_RIGHT,
	NK_N1_PTZ_CMD_STEP_UP,
	NK_N1_PTZ_CMD_STEP_DOWN,
} NK_N1PTZCommand;

/**
 *  NK_N1PTZCommand 
 */
extern DECLARE_NK_ENUM_MAP(N1PTZCommand);

/**
 *  NK_N1PTZCommand 
 */
extern DECLARE_NK_ENUM_UNMAP(N1PTZCommand);


/**
 * IRCut 
 */
typedef NK_UInt32 NK_N1IRCutFilterControlMode;

typedef enum Nk_N1IRCutControlMode
{
	 NK_N1_IRCUT_CONTROL_MODE_UNDEFINED	=   -1,
	 NK_N1_IRCUT_CONTROL_MODE_HARDWARE	=   NK_N1_UINT32_SYM('I', 'C', 'H', 0),
	 NK_N1_IRCUT_CONTROL_MODE_SOFTWARE	=  NK_N1_UINT32_SYM('I', 'C', 'S', 0),
} NK_N1IRCutControlMode;
/**
 * IRCut 
 */

//typedef NK_UInt32 NK_N1IRCutFilterMode;
//#define NK_N1_IRCUT_MODE_AUTO      NK_N1_UINT32_SYM('I', 'R', 'A', 0)
//#define NK_N1_IRCUT_MODE_DAYLIGHT  NK_N1_UINT32_SYM('I', 'R', 'D', 0)
//#define NK_N1_IRCUT_MODE_NIGHT     NK_N1_UINT32_SYM('I', 'R', 'N', 0)

typedef NK_N1PropEnum NK_N1IRCutFilterMode;

typedef enum Nk_N1IRCutMode
{
	 NK_N1_IRCUT_MODE_UNDEFINED   =   -1,
	 NK_N1_IRCUT_MODE_AUTO   =   NK_N1_UINT32_SYM('I', 'R', 'A', 0),
	 NK_N1_IRCUT_MODE_DAYLIGHT =  NK_N1_UINT32_SYM('I', 'R', 'D', 0),
	 NK_N1_IRCUT_MODE_NIGHT  =   NK_N1_UINT32_SYM('I', 'R', 'N', 0),
	 NK_N1_IRCUT_MODE_LIGHT  =   NK_N1_UINT32_SYM('I', 'R', 'L', 0),
	 NK_N1_IRCUT_MODE_SMART  =   NK_N1_UINT32_SYM('I', 'R', 'S', 0)
} NK_N1IRCutMode;

/**
 * 
 */
typedef enum Nk_N1IRCutSoftwareIrOptionLevel
{
	 NK_N1_IRCUT_SOFTWARE_IROPTION_LEVEL_UNDEFINED	=   -1,
	 NK_N1_IRCUT_SOFTWARE_IROPTION_LEVEL_LOW,
	 NK_N1_IRCUT_SOFTWARE_IROPTION_LEVEL_NORMAL,
	 NK_N1_IRCUT_SOFTWARE_IROPTION_LEVEL_HIGH
} NK_N1IRCutSoftwareIrOptionLevel;

/**
 * 
 */
typedef struct Nk_N1IRCutSoftwareIrOption {
	NK_N1IRCutSoftwareIrOptionLevel DayToNightLevel;
	NK_N1IRCutSoftwareIrOptionLevel NightToDayLevel;
}NK_N1IRCutSoftwareIrOption;

/**
 * 
 */
typedef enum Nk_N1PhotoSensitiveType
{
	 NK_N1_PHOTOSENSITIVE_TYPE_UNDEFINED	=   -1,
	 NK_N1_PHOTOSENSITIVE_TYPE_ADC,		//
	 NK_N1_PHOTOSENSITIVE_TYPE_IO,		//IO
} NK_N1PhotoSensitiveType;

/**
 * 
 */
typedef struct Nk_N1PhotoSensitiveOption {
	NK_Int nDayLevel;				//: 0 1
	NK_N1PhotoSensitiveType enPhotoSensitiveType;	//@NK_N1PhotoSensitiveType
	NK_Int nPhotosensitiveLow;		//: 0~3000nDayLevel0nDayLevel1
	NK_Int nPhotosensitiveHigh;		//: 0~3000nDayLevel0nDayLevel1
}NK_N1PhotoSensitiveOption;


/**
 * 
 */
typedef struct Nk_N1CloudPlaySetting {
	NK_Char strServer[64];		// ip
	NK_Int nPort;				//
	NK_Char strAppid[32];		//appid ODM
}NK_N1CloudPlaySetting;

/**
 * OSD
 */
typedef struct Nk_N1OsdOption {
	NK_Boolean bShowDateOsd;	//: NK_True OSD NK_False OSD
	NK_Float nDateOsdx;			//: 0.00~100.00OSDx
	NK_Float nDateOsdy;			//: 0.00~100.00OSDy
	NK_Char strNameOsd[64];		///GB2312
	NK_Boolean bShowNameOsd;	//: true OSD false OSD
	NK_Float nNameOsdx;			//: 0.00~100.00OSDx
	NK_Float nNameOsdy;			//: 0.00~100.00OSDy
}NK_N1OsdOption;

/**
 *  NK_N1IRCutMode 
 */
extern DECLARE_NK_ENUM_MAP(N1IRCutMode);

/**
 *  NK_N1IRCutMode 
 */
extern DECLARE_NK_ENUM_UNMAP(N1IRCutMode);


typedef enum Nk_N1Result
{
	/**
	 * 
	 */
	NK_N1_ERR_UNDEF					= (-1),

	/**
	 * 
	 */
	NK_N1_OK						= (0),
	NK_N1_ERR_NONE					= (NK_N1_OK),

	/**
	 * 
	 */
	NK_N1_ERR_INVALID_PARAM			= (101),	///< 
	NK_N1_ERR_INVALID_CHANNEL_STREAM_ID,		///< / ID 

	/**
	 * 
	 */
	NK_N1_ERR_DEVICE_BUSY			= (201),	///<
	NK_N1_ERR_DEVICE_NOT_SUPPORT,				///< 
	NK_N1_ERR_DEVICE_OUT_OF_MEMORY,
	NK_N1_ERR_DEVICE_OUT_OF_USER,

	/**
	 * 
	 */
	NK_N1_ERR_INVALID_OPERATE		= (301),	///< 
	NK_N1_ERR_OPERATE_TIMEOUT,					///< 

	/**
	 * 
	 */
	NK_N1_ERR_INVALID_DATAGRAM		= (401),	///< 


	/**
	 * 
	 */
	NK_N1_ERR_UPGRADE_FAILED		= (600),
	NK_N1_ERR_UPGRADE_NOT_SUPPORT,
	NK_N1_ERR_FIRMWARE_FILE_ERROR,
	NK_N1_ERR_UPGRADE_INTERRUPT,
	NK_N1_ERR_FIRMWARE_STORE_ERROR,
	NK_N1_ERR_FIRMWARE_VER_TOO_OLD,

	/**
	 * 
	 */
	NK_N1_ERR_NOT_AUTHORIZATED		= (1001),


	/**
	 * 
	 */
	NK_N1_ERR_2WAYTALK              = (1200),
	NK_N1_ERR_2WAYTALK_INVALID_ID,
	NK_N1_ERR_2WAYTALK_SEND_FAILED,
	NK_N1_ERR_2WAYTALK_BUSY,
	NK_N1_ERR_2WAYTALK_INVALID_PACK,

	/**
	 * 
	 */
	NK_N1_ERR_TIMEOUT				 = (1300),
	NK_N1_ERR_UDP_CTREAT_FAIL,
	NK_N1_ERR_UDP_SEND_FAIL,

} NK_N1Error, NK_N1Result;

typedef enum Nk_N1WriteSnResult
{
	/**
	 * 
	 */
	NK_N1_WRITESN_ERR_UNDEF					= (-1),
	/**
	 * 
	 */
	NK_N1_WRITESN_OTHER_ERR					= (0),
	/**
	 * 
	 */
	NK_N1_WRITESN_OK						= (1),
	/**
	 * ID
	 */
	NK_N1_WRITESN_ID_UNMATCH_DEVICE			= (2)

} NK_N1WriteSnResult;


/**
 *  < 1.4.0
 */
#define NK_N1Ret NK_N1Error


/**
 * Wi-Fi 
 */
typedef enum Nk_N1EthWiFiMode {

	/**
	 *  Wi-Fi
	 */
	NK_N1_ETH_WIFI_MODE_NA = (-1),

	/**
	 * 
	 */
	NK_N1_ETH_WIFI_MODE_STA = (0),

	/**
	 * 
	 */
	NK_N1_ETH_WIFI_MODE_AP,

	/**
	 * 
	 */
	NK_N1_ETH_WIFI_MODE_REP,

	/**
	 * 
	 */
	NK_N1_ETH_WIFI_MODE_AUTOREP,

        /**
         * 
        */
        NK_N1_ETH_WIFI_MODE_STATICSTA,

	NK_N1_ETH_WIFI_MODE_AUTOREPV2
} NK_N1EthWiFiMode;

/**
 * Nk_N1EthWiFiMode 
 */
static NK_EnumStrMap
NK_ENUM_MAPPER(NK_N1EthWiFiMode)[] = {

		{	NK_N1_ETH_WIFI_MODE_NA,		"None",	},
		{	NK_N1_ETH_WIFI_MODE_STA,	"Station",	},
		{	NK_N1_ETH_WIFI_MODE_AP,		"Access Point",	},
		{	NK_N1_ETH_WIFI_MODE_REP,	"Repeater",	},

};

/**
 * Wi-Fi 
 */
typedef enum Nk_N1EthWiFiAccessChannel {

	NK_N1_ETH_WIFI_ACCESS_CH_AUTO = (0),
	NK_N1_ETH_WIFI_ACCESS_CH_1,
	NK_N1_ETH_WIFI_ACCESS_CH_2,
	NK_N1_ETH_WIFI_ACCESS_CH_3,
	NK_N1_ETH_WIFI_ACCESS_CH_4,
	NK_N1_ETH_WIFI_ACCESS_CH_5,
	NK_N1_ETH_WIFI_ACCESS_CH_6,
	NK_N1_ETH_WIFI_ACCESS_CH_7,
	NK_N1_ETH_WIFI_ACCESS_CH_8,
	NK_N1_ETH_WIFI_ACCESS_CH_9,
	NK_N1_ETH_WIFI_ACCESS_CH_10,
	NK_N1_ETH_WIFI_ACCESS_CH_11,
	NK_N1_ETH_WIFI_ACCESS_CH_12,
	NK_N1_ETH_WIFI_ACCESS_CH_13,
	NK_N1_ETH_WIFI_ACCESS_CH_14,

} NK_N1EthWiFiAccessChannel;

/**
 * NK_N1EthWiFiAccessChannel 
 */
static NK_EnumStrMap
NK_ENUM_MAPPER(NK_N1EthWiFiAccessChannel)[] = {

		{	NK_N1_ETH_WIFI_ACCESS_CH_AUTO,	"Auto",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_1,		"1",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_2,		"2",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_3,		"3",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_4,		"4",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_5,		"5",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_6,		"6",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_7,		"7",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_8,		"8",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_9,		"9",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_10,	"10",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_11,	"11",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_12,	"12",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_13,	"13",	},
		{	NK_N1_ETH_WIFI_ACCESS_CH_14,	"14",	},

};

typedef enum Nk_N1ImageSceneMode {
	NK_N1_IMG_SCENE_MODE_AUTO = (0),
	NK_N1_IMG_SCENE_MODE_INDOOR,
	NK_N1_IMG_SCENE_MODE_OUTDOOR,
} NK_N1ImageSceneMode;

typedef enum Nk_N1ImageExposureMode {
	/// 
	NK_N1_IMG_EXPO_MODE_AUTO = (0),
	/// 
	NK_N1_IMG_EXPO_MODE_BRIGHT,
	/// 
	NK_N1_IMG_EXPO_MODE_DARK,
} NK_N1ImageExposureMode;

typedef enum Nk_N1ImageAutoWBMode {
	NK_N1_IMG_AWD_MODE_AUTO = (0),
	NK_N1_IMG_AWD_MODE_INDOOR,
	NK_N1_IMG_AWD_MODE_OUTDOOR,
} NK_N1ImageAutoWBMode;

typedef enum Nk_N1ImageBacklightCompensation {
	NK_N1_IMG_BL_COMP_AUTO = (0),
	NK_N1_IMG_BL_COMP_ALWAYS_ON,
	NK_N1_IMG_BL_COMP_ALWAYS_OFF,
} NK_N1ImageBacklightCompensation;

typedef enum Nk_N1LowlightMode{
	NK_N1_IMG_LL_MODE_OFF = (0),
	NK_N1_IMG_LL_MODE_ONLY_NIGHT,
	NK_N1_IMG_LL_MODE_DAY_AND_NIGHT,
	NK_N1_IMG_LL_MODE_AUTO,
} NK_N1LowlightMode;


typedef NK_UInt32 NK_N1MediaPackageType;

#define NK_N1_MEDIA_PT_UNDEF    (NK_N1_UINT32_SYM(0, 0, 0, 0))
#define NK_N1_MEDIA_PT_G711A    (NK_N1_UINT32_SYM('7', '1', '1', 'A'))
#define NK_N1_MEDIA_PT_G711U    (NK_N1_UINT32_SYM('7', '1', '1', 'U'))
#define NK_N1_MEDIA_PT_SPEEX    (NK_N1_UINT32_SYM('S', 'P', 'X', 0))
#define NK_N1_MEDIA_PT_AAC      (NK_N1_UINT32_SYM('A', 'A', 'C', 0))
#define NK_N1_MEDIA_PT_JPEG     (NK_N1_UINT32_SYM('J', 'P', 'E', 'G'))
#define NK_N1_MEDIA_PT_H264     (NK_N1_UINT32_SYM('H', '2', '6', '4'))
#define NK_N1_MEDIA_PT_H265     (NK_N1_UINT32_SYM('H', '2', '6', '5'))
#define NK_N1_MEDIA_PT_HEVC     (NK_N1_MEDIA_PT_H265)

/**
 * 
 */
typedef struct Nk_N1MediaPackage {

	/// 
	NK_N1MediaPackageType type;

	///  us
	NK_Size64 timestamp;

	/// 
	union {

		struct {

			/// 
			NK_Size width, height;

			/// 
			NK_Size framePS;

		} Video;

		struct {

			NK_Size sampleRate; ///< 8000, 11025, 16000, 22050, 24000...
			NK_Size sampleBitWidth; ///<  8/16/24/32
			NK_Size samplePerPackage;
			NK_Size track;

		} Audio;
	};
} NK_N1MediaPackage;


/**
 * N1 
 */
typedef enum Nk_N1DataPayload
{
	NK_N1_DATA_PT_UNDEF				= (-1),

	/**
	 * G.711 A-Law 
	 */
	NK_N1_DATA_PT_G711A				= (8),

	/**
	 * fisheye
	 */
	NK_N1_DATA_PT_FIXPARAM				= (103),
	/**
	 * AAC 
	 */
	NK_N1_DATA_PT_AAC				= (104),
	/**
	 * JPEG Image.
	 */
	NK_N1_DATA_PT_JPEG			 	= (26),

	/**
	 * H.264 Nal-Unit 
	 */
	NK_N1_DATA_PT_H264_NALUS		= (96),

	/**
	 * HEVC Nal-Unit 
	 */
	NK_N1_DATA_PT_HEVC_NALUS		= (97),

	NK_N1_DATA_PT_CUSTOM			= (100),

	NK_N1_DATA_PT_CUSTOM2			= (102),

} NK_N1DataPayload;

/**
 * N1 
 */
typedef enum Nk_N1VideoFrameType
{
	NK_N1_DATA_FRAME_UNUSE = 0,
    NK_N1_DATA_FRAME_BASE_IDRSLICE = 1,                              //the Idr frame at Base layer
    NK_N1_DATA_FRAME_BASE_PSLICE_REFTOIDR,                           //the P frame at Base layer,the P frame at Base layer, referenced by other frames at Base layer and reference to Idr frame
    NK_N1_DATA_FRAME_BASE_PSLICE_REFBYBASE,                          //the P frame at Base layer, referenced by other frames at Base layer
    NK_N1_DATA_FRAME_BASE_PSLICE_REFBYENHANCE,                       //the P frame at Base layer, referenced by other frames at Enhance layer
    NK_N1_DATA_FRAME_ENHANCE_PSLICE_REFBYENHANCE,                    //the P frame at Enhance layer, referenced by other frames at Enhance layer
    NK_N1_DATA_FRAME_ENHANCE_PSLICE_NOTFORREF,                       //the P frame at Enhance layer ,not referenced
    NK_N1_DATA_FRAME_ENHANCE_PSLICE_BUTT
} NK_N1VideoFrameType;

/**
 * N1 
 */
typedef enum Nk_N1DateFormat
{
	NK_N1_DATETIME_FMT_SLASH_YYYYMMDD = 0,								// YYYY/MM/DD
	NK_N1_DATETIME_FMT_SLASH_MMDDYYYY,									// MM/DD/YYYY
	NK_N1_DATETIME_FMT_SLASH_DDMMYYYY,									// DD/MM/YYYY
	NK_N1_DATETIME_FMT_DASH_YYYYMMDD,									// YYYY-MM-DD
	NK_N1_DATETIME_FMT_DASH_MMDDYYYY,									// MM-DD-YYYY
	NK_N1_DATETIME_FMT_DASH_DDMMYYYY,									// DD-MM-YYYY
	NK_N1_DATETIME_FMT_POINT_YYYYMMDD,									// YYYY.MM.DD
	NK_N1_DATETIME_FMT_POINT_MMDDYYYY,									// MM.DD.YYYY
	NK_N1_DATETIME_FMT_POINT_DDMMYYYY									// DD.MM.YYYY
}NK_N1DateFormat;
/**
 * \n
 *  @ref NkN1Utils_InitLiveSession \n
 * \n
 *
 */
typedef struct Nk_N1LiveSession
{
	/**
	 *  ID 0 
	 */
	NK_UInt32 channel_id;

	/**
	 *  ID  ID 0 
	 */
	NK_UInt32 stream_id;

	/**
	 *  ID
	 */
	NK_UInt32 session_id;

	/**
	 * 
	 * 
	 */
	NK_UInt32 sequence;

	struct
	{
		NK_N1DataPayload payload_type; ///<  @ref NK_N1_LIVE_SESS_PT_*
		NK_Size width, heigth; ///< 

	} Video;

	struct
	{
		NK_N1DataPayload payload_type; ///<  @ref NK_N1_LIVE_SESS_PT_*
		NK_UInt32 sample_rate; ///< 
		NK_UInt32 sample_bitwidth; ///< 8162432
		NK_Boolean stereo; ///< / False 

	} Audio;

	/**
	 * \n
	 * \n
	 *
	 */
	NK_PVoid user_session;

	/**
	 * 
	 */
	NK_Byte reserved[1024 * 2];

	/// @brief 
	NK_Size bandwidth;

	/// @brief 
	NK_Size bytesum;

	/// @brief 
	NK_Size timesum;

	/// @brief 
	NK_Boolean snap_shot;

} NK_N1LiveSession;


/**
 * @brief
 *  N1 
 *
 * @details
 *
 */
typedef struct Nk_N1DeviceCapabilities {


	/// \n
	///  0
	NK_UInt32 hwCode;

	/// @swVersion,SDK\n
	NK_Boolean bSuperVersion;
	/// \n
	///  ""
	NK_Char extVersion[16];
	///  x.x.x\n
	///  SDK 
	NK_Char swVersion[32];

	/// :2020-05-10T12:32:34
	NK_Char swBuildTime[32];

	/// \n
	///  HD IPCAM
	NK_Char name[64];

	/// 
	NK_Char model[64];

	/// 
	NK_Char defModel[64];

	///  RJ45 \n
	///  True
	NK_Boolean supportRJ45;

	///  WiFi \n
	///  False
	NK_Boolean supportWiFiStation;

	///  WiFi \n
	///  False
	NK_Boolean supportWiFiAP;

	/// \n
	///  @ref supportWiFiStation  @ref supportWiFiAP\n
	///  False
	NK_Boolean supportWiFiRepeater;

	///  128 \n
	///  1
	NK_Size maxMediaChannel;

	/// 
	struct {
		/// \n
		///  2
		NK_Size maxStream;

		struct {

			/// \n
			///  4
			NK_Size maxOnCommand;

		} Stream[NK_N1_DEV_MAX_MEDIA_CH_STREAM];

	} MediaChannel[NK_N1_DEV_MAX_MEDIA_CH];

	/// 
	NK_Boolean supportAutoRepeater;

	/// PIR
	NK_Boolean supportPIR;
	///  TF \n
	///  1
	NK_Size maxTFCard;

	///
	NK_Boolean supportHumanDetect;
	///
	NK_Int maxHumanDetectNum;
	///
	NK_Boolean supportFaceDetect;
	///
	NK_Int maxFaceDetectNum;

	NK_Int OdmCode;            //Odm0

	NK_Boolean spLte;                 //4G

	NK_Boolean spWiFi5;                 //WiFi5G

	NK_Boolean spWifiPair;              //WIFI

	NK_Boolean spLimitMatch;              //false

	NK_Boolean spMatchCode;              //false

	NK_Boolean spSoundPair;             //

	NK_Boolean spQRPair;              //

	NK_Boolean spFisheye;            //

	NK_Boolean spLinkvisual;             //LinkVisual

	NK_Boolean spOneNet;             //OneNetP2P

	NK_Boolean spPtUpload;            //

	NK_Boolean spMultiNet;
	/// \n
	///  0
	NK_Size maxHardDiskDriver;

	///SerialNumber
	NK_Char serialNumber[32];

	///
	NK_Char odmNumber[64];

	///ODM ID
	NK_Char odmVersion[64];

	///IPCmagicbase64
	NK_Char magic[128];

	///
	NK_Char mediaProtocolVer[32];

	///
	NK_Boolean supportUserManage;

	//
	NK_Char manufacturer[64];

	//KVS
	NK_Boolean spKVS;

	//CloudPlay
	NK_Boolean spCloudPlay;

	//
	NK_Boolean spCloudSim;

	//APN
	NK_Boolean spAPNQRPair;

	//
	NK_Boolean spAntiFlicker;

	//
	NK_Boolean spLightAlarm;

	//
	NK_Boolean spAlarmSch;

	//
	NK_Boolean spReserve1;

	//
	NK_Boolean spBlueTooth;

	//
	NK_Boolean spOneKeyCall;

	//
	NK_Boolean spReserve2;

	//
	NK_Char deviceType[32];

	//
	NK_Boolean spCruiseMode;

	//
	NK_Boolean spSoundPost;

	//
	NK_Boolean spGuardPos;

	//
	NK_Boolean spMotionTrack;

	///extSN SN
	NK_Char extSN[256];

	///extSN2 SN2
	NK_Char extSN2[256];

	//()
	NK_Int spNewTopology;

	// ssid NVR
	NK_Int spSelDoubleAP;

	///
	NK_Int spLensLinkage;

	///
	NK_Int spTMode;

	//
	NK_Int spManRepeater;
} NK_N1DeviceCapabilities;

typedef struct Nk_WifiHotSpot
{
	/**
	 *  BSSID
	 */
	NK_Char bssid[32];
	/**
	 * 0 
	 */
	NK_Int channel;
	/**
	 * 
	 */
	NK_Int dBm, sdBm;
	/**
	 * 
	 */
	NK_Int age;

	/**
	 *  ESSID
	 */
	NK_Char essid[128];

	/**
	 *  PSK
	 */
	NK_Char psk[32];

	/*
	* 
	*/
	NK_Char encrypt[64];
}NK_WifiHotSpot;


typedef enum Nk_WarningToneType
{
	NK_N1_MOTION_DETECTION_WARNING_TONE_DEFAULT = 0,
	NK_N1_MOTION_DETECTION_WARNING_TONE_CUSTOM,
	NK_N1_MOTION_DETECTION_WARNING_TONE_UNDEF
}NK_WarningToneType;

typedef enum Nk_LightAlarmMode
{
	NK_N1_MOTION_DETECTION_LIGHT_ALARM_SOILD = 0,
	NK_N1_MOTION_DETECTION_LIGHT_ALARM_FLASH,
	NK_N1_MOTION_DETECTION_LIGHT_ALARM_UNDEF
}NK_LightAlarmMode;

typedef struct Nk_N1MotionDetectAlarm
{
	NK_WarningToneType warningToneType;///<

	struct
	{
		NK_Boolean enabled; 	///<
		NK_LightAlarmMode mode;	///
		NK_Int durationsec;		///

	} LightAlarm;

}NK_N1MotionDetectAlarm;

/*
 * GSM
 */
typedef struct Nk_N1GsmNet
{
	NK_Char strAPN[64];		///<APN
	NK_Char strUserName[64];	///<
	NK_Char strPassWord[64];	///<
	NK_Char strAuthMode[32];	///<
	struct
	{
		/*
		 * IPV4
		 */
		struct
		{
			NK_Boolean bEnabled;	///<
			NK_Char strIP[32];	///<IP
			NK_Char strGateWay[32];	///<
		}IPV4;

		/*
		 * IPV6
		 */
		struct
		{
			NK_Boolean bEnabled;	///<
			NK_Char strIP[32];	///<IP
			NK_Char strGateWay[32];	///<
		}IPV6;

	} stGsmEtherNet;
	/*
	 * 
	 */
	struct
	{
		/*
		 * 
		 */
		NK_Boolean bAuxiliary;
		/*
		 * 
		 */
		struct
		{
			NK_Char strDomainName[64];//
		}DomainNameList[8];
	}stGsmNetDiagnose;
	/*
	 * 
	 */
	struct
	{
		/*
		 * 
		 */
		NK_N1PropEnum nMode;	//@NK_N1CloudSimMode
	}stCloudSim;
	/*
	 * GSM DNS
	 */
	struct
	{
		/*
		 * 
		 */
		NK_Boolean bEnabled;
		/*
		 * DNS
		 */
		NK_Char strSuffix[32];

	}stGsmDns;
}NK_N1GsmNet;

/*
 * FTP
 */
typedef struct Nk_N1FtpOption
{
	NK_Boolean bEnableFTP;		//ftp 
	NK_UInt32 nFTPPort;		 	//
	NK_Char strFTPuser[32];		//
	NK_Char strFTPpassword[64];	//
	NK_Char szFTPServerIP[64];	//
	NK_Char szFTPfolder[128];	//
	NK_Char szFtpServerVideoPath[128];	 //
	NK_Char szFtpServerPicturePath[128];	//
	NK_UInt32 nFtpTimeInterval;	//
	NK_UInt32 nFtpUploadWays;	// 2 4
	NK_UInt32 nFtpUploadContent;  // 2 4 6
	NK_Boolean bFtpSchduleEnable; //
	NK_UInt32 stFtpSchedule[7];	 //24bit24
	NK_Boolean bServerSyncEnble;	//
	NK_UInt32 nServerSyncType;		// 
	NK_UInt32 nServerSyncTime;		//

}NK_N1FtpOption;


/*
 * 
 */
#define NK_N1_DEV_MAX_ALARM_SCHEDULE 	(3)	//3
#define NK_N1_DEV_MAX_ALARM_SCHEME 		(7)	//7

typedef struct Nk_N1AlarmSchedule
{
	struct
	{
		///<
		NK_Boolean enabled;
		///<24scheme[0]scheme[1],0~12423~0
		NK_UInt32 scheme[NK_N1_DEV_MAX_ALARM_SCHEME];
	} AlarmSchedule[NK_N1_DEV_MAX_ALARM_SCHEDULE];

}NK_N1AlarmSchedule;

/**
 * 
 */
typedef struct Nk_N1AlarmSectionSlot
{
    NK_Int          enable;			//
    NK_UInt32       nScheduleType;	/////////
    NK_Int          nType;			//
    NK_UInt32       chnMask; 		//
    NK_UInt32       nStartTime; 	//,
    NK_UInt32       nStopTime;  	//,
} NK_N1AlarmSectionSlot;

/**
 * 
 */
typedef struct Nk_N1AlarmScheduleV2 ////
{
    NK_Int			bEnable; 		/*  */
    NK_N1AlarmSectionSlot stSectionSlot[8];//8
}NK_N1AlarmScheduleV2;

/*
 * 
 */
typedef struct Nk_N1AlarmTone
{
	//, NK_N1_AUDIO_CODEC_G711A  NK_N1_AUDIO_CODEC_AAC
	NK_N1AudioEncCodec codetype;
	//
	NK_UInt32 samplerate;	/// 800016000
	//
	NK_Char *data;			///base64
	//
	NK_UInt32 datalen;		///base64

}NK_N1Nk_N1AlarmTone;


typedef enum Nk_N1VideoHumanDetectSensitivity
{
	NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOWEST = (0),
	NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOW,
	NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_NORMAL,
	NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGH,
	NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGHEST
}NK_VideoHumanDetectSensitivity;


typedef struct Nk_N1VideoHumanDetect {

	//

	NK_Boolean enabled;

	//

	NK_Boolean enabledDrawRegion;

	//

	NK_VideoHumanDetectSensitivity sensitivityLevel;


}NK_N1VideoHumanDetect;

//
typedef enum Nk_N1TopologyNum
{
	//
	NK_N1_TOPOLOHY_REPORT = (0),
}Nk_N1TopologyNum;

typedef struct Nk_N1PackageInfo {
	//
	Nk_N1TopologyNum Type;
	NK_UInt32 TimeCur;
	NK_Int interval;
}Nk_N1PackageInfo;


typedef struct Nk_N1VideoFaceDetect {

	//

	NK_Boolean enabled;

	//

	NK_Boolean enabledDrawRegion;

	//

	NK_Int sensitivityLevel;



}NK_N1VideoFaceDetect;

/**
 * N1 \n
 * 
 *
 *
 */
typedef struct Nk_N1DataFrame
{
	NK_Size n_vectors; ///<  Vectors 

	struct
	{
		NK_PVoid raw; ///<
		NK_Size len;

	} Vectors[1024];

} NK_N1DataFrame;

typedef struct Nk_N1MacParam
{
	NK_Char WifiMac[24]; //WIFI Mac
	NK_Char EthMac[24];//Eth Mac
} Nk_N1MacParam;

typedef struct Nk_N1ChipParam
{
	NK_Char ChipUid[512];
	NK_Char ChipUid_Ex[512];
} Nk_N1ChipParam;

typedef struct Nk_N1ScreenParam
{
	NK_Int Module; //
	NK_Int Manufacturer;//
} Nk_N1ScreenParam;

typedef enum Nk_ImageTransmissionModel
{
	NK_N1_IMAGE_MODEL_UNDEF = -1,
	NK_N1_IMAGE_LOW_BPS_MODEL = 0,
	NK_N1_IMAGE_COMPATIBILITY_MODE,
	NK_N1_IMAGE_USERDEFINED_MODE
}NK_ImageTransmissionModel;

///
/// @brief
///  N1 
///
typedef struct Nk_N1VideoEncoder {

	/// 
	NK_N1PropEnum Codec;

	union {
		struct {

			/// 
			NK_N1PropEnum H264Profile;

			/// 
			NK_N1PropEnum Resolution;

			/// 
			NK_N1PropEnum BitRateCtrlMode;

			/// kbps
			NK_N1PropInteger BitRate;

			/// fps
			NK_N1PropInteger FrameRate;

			///  @NK_ImageTransmissionModel
			NK_N1PropInteger ImageTransMissionModel;

			/// frames
			NK_N1PropInteger KeyFrameInterval;

			/// Gop:
			NK_N1PropInteger Gop;

		} H264, H265, HEVC;
	};

} NK_N1VideoEncoder;

/**
 * @brief
 *  
 */
typedef struct Nk_N1EthConfig {

	/**
	 *
	 * +-------------+------------+------------+------------+------------+------------+
	 * |             | ESSID      | PSK        | EnableDHCP | HwAddr     | { IPv4 }   |
	 * +-------------+------------+------------+------------+------------+------------+
	 * | NetWired    | n          | n          | y          | y          | y          |
	 * +-------------+------------+------------+------------+------------+------------+
	 * | NetWiFi     | y          | y          | y          | y          | y          |
	 * +-------------+------------+------------+------------+------------+------------+
	 *
	 */

	/**
	 *  / NVR  ESSID
	 */
	NK_N1PropString ESSID;

	/**
	 *  classify  NK_N1_LAN_SETUP_WIFIAP \n
	 * \n
	 *  classify  NK_N1_LAN_SETUP_WIFISTA  NK_N1_LAN_SETUP_WIFINVR \n
	 *  / NVR  ESSID 
	 */
	NK_N1PropString PSK;

	/**
	 *  classify  NK_N1_LAN_SETUP_WIFIAP \n
	 *  DHCP \n
	 *  classify  NK_N1_LAN_SETUP_WIFISTA \n
	 *  DHCP \n
	 *  classify  NK_N1_LAN_SETUP_WIFINVR \n
	 *  False
	 */
	NK_N1PropBoolean EnableDHCP;

	/**
	 * 
	 */
	NK_N1PropHwAddr HwAddr;

	/**
	 * IP 
	 */
	NK_N1PropIPv4 IPAddress, Netmask, Gateway, DomainNameServer;

	/**
	 * Wi-Fi  @ref Nk_N1EthWiFiMode 
	 */
	NK_N1PropEnum WiFiMode;

	/**
	 * MTU
	 */
	NK_UInt32 Mtu;
	/**
	 * Wi-Fi \n
	 *  @ref _Station @ref Station\n
	 *  Wi-Fi  essid  @ref essid  @ref passphrase \n
	 *  @ref Station  @ref StationAlternative\n
	 * @ref Station::essid  @ref Station::passphrase \n
	 * @ref AccessPoint::essid  @ref AccessPoint::passphrase \n
	 */
	struct {

		/**
		 * 
		 */
		NK_Char essid[32];

		/**
		 *  @ref essid 
		 */
		NK_Char passphrase[64];

		/**
		 *  SSID 
		 */
		NK_Boolean hidden;

		/**
		 *  @ref NK_N1EthWiFiAccessChannel\n
		 * 
		 */
		NK_N1PropEnum AccessChannel;

	} _Station, _StationAlternative, _AccessPoint, *Station, *StationAlternative, *AccessPoint;

	/**
	 * 
	 */
	NK_Int connection;
    /**
     * 
     */
	NK_Int stationsignal;
	/**
	 * 
	 */
	struct {

		/**
		 * 
		 */
		NK_N1PropHwAddr BssID;

		/**
		 * 
		 */
		NK_N1PropInteger Rate;

	} Connection[8];

	/// 
	NK_Boolean temporary;

	/// macNK_Truemac@changemac
	NK_Boolean bSpChangemac;

	/// mac
	NK_Boolean changemac;

} NK_N1EthConfig;


typedef enum Nk_N1LanSetupClassify
{

	NK_N1_LAN_SETUP_UNDEF = (-1),

	/**
	 * 
	 */
	NK_N1_LAN_SETUP_INFO,

	/**
	 *  NK_N1Lansetup::Time
	 */
	NK_N1_LAN_SETUP_TIME,

	/**
	 * RTC, NK_N1Lansetup::Time
	 */
	NK_N1_LAN_SETUP_RTC,

	/**
	 *  NK_N1Lansetup::IRCutFilter
	 */
	NK_N1_LAN_SETUP_IRCUT,

	/**
	 *  NK_N1Lansetup::VideoImage
	 */
	NK_N1_LAN_SETUP_VIMG,

	/**
	 *  NK_N1Lansetup::VideoEncoder
	 */
	NK_N1_LAN_SETUP_VENC,

	/**
	 *  NK_N1Lansetup::PanTiltZoom
	 */
	NK_N1_LAN_SETUP_PTZ,

	NK_N1_LAN_SETUP_NET_WIRED,
	NK_N1_LAN_SETUP_NET_WIFI,

	/**
	 * DNS 
	 */
	NK_N1_LAN_SETUP_DNS,

	/**
	 * P2P 
	 */
	NK_N1_LAN_SETUP_P2P,

	/**
	 * 
	 */
	NK_N1_LAN_SETUP_FACTROY_RESET,

	/**
	 * RTSP 
	 */
	NK_N1_LAN_SETUP_RTSP,

	/**
	 *  OSD 
	 */
	NK_N1_LAN_SETUP_VOSD,

	/**
	 * 
	 */
	NK_N1_LAN_SETUP_VPMSK,
	NK_N1_LAN_SETUP_HICONN,

	/**
	 * Onvif 
	 */
	NK_N1_LAN_SETUP_ONVIF,

	/// 
	NK_N1_LAN_SETUP_NTP = 0x1021,

	/// 
	NK_N1_LAN_SETUP_CALENDAR = 0x1060,

	///  NK_N1LanSetup::VideoImageAdvanced
	NK_N1_LAN_SETUP_VIM_ADV = 0x4010,

	/// 
	NK_N1_LAN_SETUP_AIO = 0x6010,

	///  NK_N1LanSetup::AudioEncoder
	NK_N1_LAN_SETUP_AENC = 0x6040,


} NK_N1LanSetupClassify;


/**
 * N1 
 */
typedef struct Nk_N1LanSetup
{
	/**
	 * 
	 */
	NK_N1LanSetupClassify classify;

	/**
	 * 
	 */
	NK_Int channel_id;

	/**
	 * 
	 */
	NK_Int stream_id;

	/**
	 * 
	 *
	 */
	NK_Size ref_width, ref_height;

	union {

		/**
		 * 
		 *  classify  NK_N1_LAN_SETUP_INFO 
		 */
		struct {

			/**
			 *  ID 
			 */
			NK_Char cloud_id[32];

			/**
			 * 
			 */
			NK_Char model[32];

			/**
			 * 
			 */
			NK_Char version[32];

			/**
			 *  1 256
			 */
			NK_Size live_channels;

			/**
			 *  @ref live_channels 
			 */
			struct {
				/**
				 *  1 8
				 */
				NK_Size stream_channels;

			} LiveChannels[128];

			/**
			 * 
			 */
			NK_UInt32 hardware_code;

			/**
			 * 
			 */
			NK_Char manufacturer[32];

		} Info;

		/**
		 * 
		 *  classify  NK_N1_LAN_SETUP_TIME 
		 */
		struct 	{

			/**
			 * UTC 197011000000
			 */
			NK_UTC1970 utc;

			/**
			 * 
			 */
			NK_TimeZone gmt;

			/**
			 * 
			 */
			NK_Boolean dst;

			/**
			 * RTC 
			 */
			NK_UTC1970 rtc;

		} Time;

		struct {
			NK_Boolean jalaali;
		} Calendar;

		struct {
			NK_Boolean enabled;
			NK_Char domain[64];
		} NTP;

		/**
		 * 
		 */
		struct {

			/**
			 *  @ref NK_N1IRCutFilterMode
			 */
			NK_N1PropEnum Mode;

			/**
			 * 
			 */
			NK_N1PropInteger DayToNightFilterTime, NightToDayFilterTime;

		} IRCutFilter;

		/**
		 * 
		 *  classify  NK_N1_LAN_SETUP_VIMG 
		 */
		struct 	{

			/**
			 * 
			 */
			NK_N1PropInteger PowerLineFrequenceMode;

			/**
			 * 
			 */
			NK_N1PropBoolean AntiFlickerMode;

			/**
			 * 
			 */
			NK_N1PropEnum CaptureResolution;

			/**
			 * 
			 */
			NK_N1PropInteger CaptureFrameRate;

			/**
			 * 
			 *  ISP 
			 */
			NK_N1PropInteger BrightnessLevel, ContrastLevel, SharpnessLevel, SaturationLevel, HueLevel;

			/**
			 * 
			 */
			NK_N1PropBoolean Flip, Mirror;

			/**
			 * 
			 */
			struct {

				/**
				 * 
				 */
				NK_N1PropBoolean Show;

				/**
				 * 
				 */
				NK_N1PropEnum TextEncoding;

				/**
				 * 
				 */
				NK_N1PropString Text;

			} Title;

			/**
			 * 
			 */
			struct {
				/**
				 * 
				 */
				NK_N1PropBoolean Enabled;

				/**
				 * 
				 */
				NK_N1PropInteger SensitivityLevel;

				/**
				 * 
				 * 
				 *  True 
				 *  32x24
				 *
				 */
				struct {
					/**
					 *  32x24
					 */
					NK_Size width, height;
					NK_Byte matrix[24][32];
				} Mask;

			} MotionDetection;

			/**
			 * 
			 */
			NK_N1PropInteger ColorStyle;

		} VideoImage;

		///
		///  NK_N1_LAN_SETUP_VIM_ADV 
		///
		struct {

			NK_N1PropEnum SceneMode;
			NK_N1PropInteger Denoise3D;
			NK_N1PropInteger DigitalWDR;
			/// 
			NK_N1PropEnum ExposureMode;
			/// 
			NK_N1PropEnum AutoWBMode;
			/// 
			NK_N1PropInteger ManualSharpen;
			//
			NK_N1PropBoolean ManualSharpenSwitch;
			/// 
			NK_N1PropEnum BacklightCompensation;
			///Lowlight
			NK_N1PropEnum LowlightMode;
		} VideoImageAdvanced;

		struct {

			NK_N1PropInteger SampleRate;
			NK_N1PropInteger SampleBitWidth;
			NK_N1PropInteger InputVolume;
			NK_N1PropInteger OutputVolume;
			NK_N1PropEnum InputMode;

		} AudioIO;

		struct {
			NK_Boolean enabled;
			NK_N1PropEnum Encodec;
		} AudioEncoder;

		/**
		 * 
		 */
		NK_N1VideoEncoder VideoEncoder;

		/**
		 * 
		 */
		struct {

            NK_N1PropBoolean Enabled;

			/**
			 *  @ref_width  @ref_height 
			 */
			struct {

				/**
                 * 
                 */
				NK_N1PropBoolean Enabled;

                NK_Int Color;

				NK_DFloat x,y,width,height;

			} Mask[4];

		} VideoPrivacyMask;

		/**
		 * 
		 */
		struct {

			/**
			 * 
			 */
			NK_N1PropEnum Method;

			struct {

				/**
				 * 
				 */
				NK_N1PropBoolean Enabled;

				/**
				 * 
				 */
				NK_DFloat x, y;

				/**
				 * 
				 *  True  @ref Text  UTF-8 GB2312
				 */
				NK_Boolean textUTF8;

				/**
				 * 
				 */
				NK_N1PropString Text;

			} Title;

			struct {

				/**
				 * 
				 */
				NK_N1PropBoolean Enabled;

				/**
				 * 
				 */
				NK_DFloat x, y;

				/**
				 * 
				 *  True  @ref Text  UTF-8 GB2312
				 */
				NK_Boolean textUTF8;

				/**
				 * 
				 */
				NK_N1PropString Text;

			}ExpandTitle[MAX_EXPAND_TITLE];

			struct {

				/**
				 * 
				 */
				NK_N1PropBoolean Enabled;

				/**
				 * 
				 */
				NK_DFloat x, y;

				/**
				 * 
				 */
				NK_N1PropBoolean DisplayWeekday;

				/**
				 * 
				 */
				NK_N1PropBoolean DisplayChinese;

				/**
				 *  12 
				 */
				NK_N1PropBoolean TimeFormt12HRs;

				/**
				 * 
				 */
				NK_N1PropEnum DateFormat;

			} Time;

		} VideoOnScreenDisplay;

		/**
		 * 
		 *  classify  NK_N1_LAN_SETUP_PTZ 
		 */
		struct {

			NK_N1PTZCommand command;

			/**
			 *  NK_N1_LAN_SETUP_PTZ_CMD_TILT_*  NK_N1_LAN_SETUP_PTZ_CMD_PAN_* \n
			 * \n
			 *  NK_N1_LAN_SETUP_PTZ_CMD_STOP 
			 *
			 */
			NK_Boolean step;

			/**
			 *  command  NK_N1_LAN_SETUP_PTZ_CMD_*_PRESET 
			 */
			NK_Integer preset_position;

			/**
			 * 
			 */
			NK_N1PropInteger Speed;

		} PanTiltZoom;


		/**
		 *  NVR \n
		 *  NVR 
		 */
		NK_N1EthConfig NetWired, NetWiFi;

		/**
		 * DNS 
		 */
		struct {

			/**
			 *  DNS 
			 */
			NK_N1PropIPv4 Preferred;

			/**
			 *  DNS 
			 */
			NK_N1PropIPv4 Alternative;

		} DNS;


		/**
		 * P2P 
		 */
		struct {

			NK_N1PropBoolean Enabled;

		} PtoP;

		/**
		 * Onvif 
		 */
		struct {

			/**
			 * IP 
			 * 
			 */
			NK_N1PropBoolean IPAutoAdaption;

			/**
			 * 
			 *  @ref IPAutoAdaption 
			 *  @ref IPAutoAdaption  @ref ipAutoAdaptionActived  IP 
			 *
			 */
			NK_Boolean ipAutoAdaptionActived;


		} Onvif;
	};

} NK_N1LanSetup;


/**
 *  NK_N1LanSetup 
 *
 */
static inline NK_Void
NK_N1_LAN_SETUP_DUMP(NK_N1LanSetup *__LanSetup)
{
	NK_Int i = 0, ii = 0;
	NK_TermTable Table;
	NK_Char text[64];
	NK_CHECK_POINT();
	NK_TermTbl_BeginDraw(&Table, "Lan Setup Data Field", 80, 4);

	if (NK_N1_LAN_SETUP_TIME == (__LanSetup)->classify) {
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Time");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "UTC", "%u", (__LanSetup)->Time.utc);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Time Zone", "%d", (__LanSetup)->Time.gmt);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "DST", "%s", (__LanSetup)->Time.dst ? "Enabled" : "Disabled");
	} else if (NK_N1_LAN_SETUP_VIMG == (__LanSetup)->classify) {
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Video Image");
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Channel", "%d", (__LanSetup)->channel_id);
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Title");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Show", "%s", (__LanSetup)->VideoImage.Title.Show.val ? "Yes" : "No");
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Text", "%s", (__LanSetup)->VideoImage.Title.Text.val);
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Color");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Hue Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.HueLevel.val, (__LanSetup)->VideoImage.HueLevel.min, (__LanSetup)->VideoImage.HueLevel.max);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Sharpness Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.SharpnessLevel.val, (__LanSetup)->VideoImage.SharpnessLevel.min, (__LanSetup)->VideoImage.SharpnessLevel.max);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Contrast Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.ContrastLevel.val, (__LanSetup)->VideoImage.ContrastLevel.min, (__LanSetup)->VideoImage.ContrastLevel.max);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Brightness Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.BrightnessLevel.val, (__LanSetup)->VideoImage.BrightnessLevel.min, (__LanSetup)->VideoImage.BrightnessLevel.max);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Saturation Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.SaturationLevel.val, (__LanSetup)->VideoImage.SaturationLevel.min, (__LanSetup)->VideoImage.SaturationLevel.max);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Flip / Mirror", "%s / %s",
			(__LanSetup)->VideoImage.Flip.val ? "Yes" : "No", (__LanSetup)->VideoImage.Mirror.val ? "Yes" : "No");
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Motion Detection");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Enabled", "%s", (__LanSetup)->VideoImage.MotionDetection.Enabled.val ? "Yes" : "No");
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Sensitivity Level", "%d [%d, %d]",
			(__LanSetup)->VideoImage.MotionDetection.SensitivityLevel.val,
			(__LanSetup)->VideoImage.MotionDetection.SensitivityLevel.min,
			(__LanSetup)->VideoImage.MotionDetection.SensitivityLevel.max);
		NK_TermTbl_PutText(&Table, NK_False, "%s (%u x %u)", "Mask",
				(__LanSetup)->VideoImage.MotionDetection.Mask.width, (__LanSetup)->VideoImage.MotionDetection.Mask.height);
		for (i = 0; i < (NK_Int)((__LanSetup)->VideoImage.MotionDetection.Mask.height); ++i) {
			NK_Char mask[80];
			NK_BZERO(mask, sizeof(mask));
			for (ii = 0; ii < (NK_Int)((__LanSetup)->VideoImage.MotionDetection.Mask.width); ++ii) {
				mask[ii * 2] = mask[ii * 2 + 1] = (__LanSetup)->VideoImage.MotionDetection.Mask.matrix[i][ii] ? 'O' : '.';
			}
			NK_TermTbl_PutText(&Table, NK_False, "%s", mask);
		}

	} else if (NK_N1_LAN_SETUP_VENC == (__LanSetup)->classify) {
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Video Encoder");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Channel", "%d", (__LanSetup)->channel_id);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Stream", "%d", (__LanSetup)->stream_id);
		if (NK_N1_VENC_CODEC_H264 == (__LanSetup)->VideoEncoder.Codec.val) {
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Resolution", "%d", (__LanSetup)->VideoEncoder.H264.Resolution.val);
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Bit Rate", "%d", (__LanSetup)->VideoEncoder.H264.BitRate.val);
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Frame Rate", "%d", (__LanSetup)->VideoEncoder.H264.FrameRate.val);
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Key Frame Interval", "%d", (__LanSetup)->VideoEncoder.H264.KeyFrameInterval.val);
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Bit Rate Control Mode", "%s", NK_ENUM_MAP(N1BitRateCtrlMode, (NK_N1BitRateCtrlMode)((__LanSetup)->VideoEncoder.H264.BitRateCtrlMode.val)));
		}
	} else if (NK_N1_LAN_SETUP_VPMSK == (__LanSetup)->classify) {

		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Video Privacy Mask");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Channel", "%d", (__LanSetup)->channel_id);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Enabled", "%s", (__LanSetup)->VideoPrivacyMask.Enabled.val ? "Yes" : "No");
		for (i = 0; i < sizeof((__LanSetup)->VideoPrivacyMask.Mask) / sizeof((__LanSetup)->VideoPrivacyMask.Mask[0]); ++i) {
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Mask", "%u,%u,%u,%u",
					(NK_UInt32)((__LanSetup)->VideoPrivacyMask.Mask[i].x),
					(NK_UInt32)((__LanSetup)->VideoPrivacyMask.Mask[i].y),
					(NK_UInt32)((__LanSetup)->VideoPrivacyMask.Mask[i].width),
					(NK_UInt32)((__LanSetup)->VideoPrivacyMask.Mask[i].height));
		}
	} else if (NK_N1_LAN_SETUP_VOSD == (__LanSetup)->classify) {

		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Video OSD");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Channel", "%d", (__LanSetup)->channel_id);
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Reference Size", "%ux%u", (NK_UInt32)((__LanSetup)->ref_width), (NK_UInt32)((__LanSetup)->ref_height));
		NK_TermTbl_PutText(&Table, NK_True, "Title");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Show", "%s", (__LanSetup)->VideoOnScreenDisplay.Title.Enabled.val ? "Yes" : "No");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Position", "(%u, %u)",
				(NK_UInt32)((__LanSetup)->VideoOnScreenDisplay.Title.x), (NK_UInt32)((__LanSetup)->VideoOnScreenDisplay.Title.y));
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Text", "%s", (__LanSetup)->VideoOnScreenDisplay.Title.Text.val);
		NK_TermTbl_PutText(&Table, NK_True, "Time");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Show", "%s", (__LanSetup)->VideoOnScreenDisplay.Time.Enabled.val ? "Yes" : "No");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Show Weekday", "%s", (__LanSetup)->VideoOnScreenDisplay.Time.DisplayWeekday.val ? "Yes" : "No");
//		NK_TermTbl_PutKeyInt32(&Table, NK_False, "Date Format", (__LanSetup)->VideoOnScreenDisplay.osdType);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Time Format", "%s", (__LanSetup)->VideoOnScreenDisplay.Time.TimeFormt12HRs.val ? "12HRs" : "24HRs");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Position", "(%u, %u)",
				(NK_UInt32)((__LanSetup)->VideoOnScreenDisplay.Time.x),
				(NK_UInt32)((__LanSetup)->VideoOnScreenDisplay.Time.y));

	}else if (NK_N1_LAN_SETUP_PTZ == (__LanSetup)->classify) {

		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Pan Tilt Zoom");
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Channel", "%d", (__LanSetup)->channel_id);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Command", NK_ENUM_MAP(N1PTZCommand, (__LanSetup)->PanTiltZoom.command));
		if (NK_N1_PTZ_CMD_SET_PRESET == (__LanSetup)->PanTiltZoom.command
				|| NK_N1_PTZ_CMD_GOTO_PRESET == (__LanSetup)->PanTiltZoom.command
				|| NK_N1_PTZ_CMD_CLEAR_PRESET == (__LanSetup)->PanTiltZoom.command) {
			NK_TermTbl_PutKeyValue(&Table, NK_False, "Preset Position", "%d", (__LanSetup)->PanTiltZoom.preset_position);
		}
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Speed", "%d [%d, %d]", (__LanSetup)->PanTiltZoom.Speed.val,
				(__LanSetup)->PanTiltZoom.Speed.min, (__LanSetup)->PanTiltZoom.Speed.max);
	} else if (NK_N1_LAN_SETUP_NET_WIRED == (__LanSetup)->classify
			|| NK_N1_LAN_SETUP_NET_WIFI == (__LanSetup)->classify) {

		if (NK_N1_LAN_SETUP_NET_WIFI == (__LanSetup)->classify) {

			if ((NK_N1_ETH_WIFI_MODE_STA == (__LanSetup)->NetWiFi.WiFiMode.val
					|| NK_N1_ETH_WIFI_MODE_REP == (__LanSetup)->NetWiFi.WiFiMode.val)
					&& NK_Nil != (__LanSetup)->NetWiFi.Station) {
				NK_TermTbl_PutText(&Table, NK_True, "%s", "Wi-Fi Station");
				NK_TermTbl_PutKeyValue(&Table, NK_False, "EssID", "%s", (__LanSetup)->NetWiFi.Station->essid);
				NK_TermTbl_PutKeyValue(&Table, NK_True, "Passphrase", "%s", (__LanSetup)->NetWiFi.Station->passphrase);
			}

			if (NK_N1_ETH_WIFI_MODE_REP == (__LanSetup)->NetWiFi.WiFiMode.val
					&& NK_Nil != (__LanSetup)->NetWiFi.StationAlternative) {
				NK_TermTbl_PutText(&Table, NK_True, "%s", "Wi-Fi Station Alternative");
				NK_TermTbl_PutKeyValue(&Table, NK_False, "EssID", "%s", (__LanSetup)->NetWiFi.StationAlternative->essid);
				NK_TermTbl_PutKeyValue(&Table, NK_True, "Passphrase", "%s", (__LanSetup)->NetWiFi.StationAlternative->passphrase);
			}

			if ((NK_N1_ETH_WIFI_MODE_AP == (__LanSetup)->NetWiFi.WiFiMode.val
					|| NK_N1_ETH_WIFI_MODE_REP == (__LanSetup)->NetWiFi.WiFiMode.val)
					&& NK_Nil != (__LanSetup)->NetWiFi.AccessPoint) {
				NK_TermTbl_PutText(&Table, NK_True, "%s", "Wi-Fi Access Point");
				NK_TermTbl_PutKeyValue(&Table, NK_False, "EssID", "%s", (__LanSetup)->NetWiFi.AccessPoint->essid);
				NK_TermTbl_PutKeyValue(&Table, NK_True, "Passphrase", "%s", (__LanSetup)->NetWiFi.AccessPoint->passphrase);
			}

		} else {
			NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Wired Net");
		}
		NK_N1_PROP_HWADDR_STR(&(__LanSetup)->NetWiFi.HwAddr, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Hardware Address", "%s", text);
		NK_TermTbl_PutKeyValue(&Table, NK_False, "DHCP", "%s", (__LanSetup)->NetWiFi.EnableDHCP.val ? "Enabled" : "Disabled");
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->NetWiFi.IPAddress, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "IP Address", "%s", text);
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->NetWiFi.Netmask, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Netmask", "%s", text);
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->NetWiFi.Gateway, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Gateway", "%s", text);
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->NetWiFi.DomainNameServer, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "DNS", "%s", text);
	} else if (NK_N1_LAN_SETUP_DNS == (__LanSetup)->classify) {
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->DNS.Preferred, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Preferred DNS", "%s", text);
		NK_N1_PROP_IPV4_NTOA(&(__LanSetup)->DNS.Alternative, text, sizeof(text));
		NK_TermTbl_PutKeyValue(&Table, NK_False, "Alternative DNS", "%s", text);
	} else if (NK_N1_LAN_SETUP_P2P == (__LanSetup)->classify) {
		NK_TermTbl_PutKeyValue(&Table, NK_False, "P2P", "%s", (__LanSetup)->PtoP.Enabled.val ? "Enabled" : "Disabled");
	} else if (NK_N1_LAN_SETUP_ONVIF == (__LanSetup)->classify) {
		NK_TermTbl_PutText(&Table, NK_True, "%-48s", "Onvif");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "IP Audio Adaption Enabled", "%s", (__LanSetup)->Onvif.IPAutoAdaption.val ? "Enabled" : "Disabled");
		NK_TermTbl_PutKeyValue(&Table, NK_False, "IP Audio Adaption Actived", "%s", (__LanSetup)->Onvif.ipAutoAdaptionActived ? "Actived" : "Deactived");
	}

	NK_TermTbl_EndDraw(&Table);
}

/**
 * N1 
 *
 */
typedef NK_Size Nk_N1NotificationType;
#define NK_N1_NOTF_NA                 (0)     ///< 
#define NK_N1_NOTF_MOTION_DETECTED    (0x200) ///< 

#define NK_N1_NOTF_VIDEO_LOSS         (0x400) ///< 
#define NK_N1_NOTF_VIDEO_SHELTER      (0x402) ///< 

#define NK_N1_NOTF_HDD_NOT_FOUND      (0x700)  ///< 
#define NK_N1_NOTF_HDD_FULL           (0x702)  ///< 
#define NK_N1_NOTF_HDD_RECORD_ERR     (0x704)  ///< 

#define NK_N1_NOTF_REMOTE_KEYPAD      (0x10000) ///< 
#define NK_N1_NOTF_DOOR_MAGNETIC      (0x11000) ///< 

#define NK_N1_NOTF_ONLY_MOTION_DETECTED    (0x11200) ///< 
#define NK_N1_NOTF_PIR_DETECTED       (0x12000) ///< 
#define NK_N1_NOTF_SMOKE_DETECTED     (0x13000) ///< 
#define NK_N1_NOTF_FACE_DETECTED     (0x14000) ///< 
#define NK_N1_NOTF_HUMAN_DETECTED     (0x15000) ///< 
#define NK_N1_NOTF_LIGHTON_MSG     (0x16000) ///< 
#define NK_N1_NOTF_LIGHTOFF_MSG     (0x17000) ///< 
#define NK_N1_NOTF_AUDALMON_MSG     (0x18000) ///< 
#define NK_N1_NOTF_AUDALMOFF_MSG     (0x19000) ///< 
#define NK_N1_NOTF_RBLEDON_MSG     (0x20000) ///< 
#define NK_N1_NOTF_RBLEDOFF_MSG     (0x21000) ///< 
#define NK_N1_NOTF_TAMPER_DETECTED_IPC     (0x22000) ///ipc
#define NK_N1_NOTF_TAMPER_DETECTED_TF     (0x23000) ///TF
#define NK_N1_NOTF_VEHICLE_DETECTED     (0x24000) ///



/**
 * N1 
 */
typedef struct Nk_N1Notification
{
	Nk_N1NotificationType type;
	NK_Size remainTime;//

	union {

		///  @ref NK_N1Notification::type  NK_N1_NOTF_MOTION_DETECTED 
		struct {
			NK_UInt32 reserved;
		} MotionDetected;

		///  @ref NK_N1Notification::type  NK_N1_NOTF_PIR_DETECTED 
		struct {
			NK_UInt32 reserved;
		} PIRDetected;
	};

} NK_N1Notification;



/**
 * 
 */
typedef struct Nk_WiFiHotSpot
{
	/**
	 *  BSSID
	 */
	NK_Char bssid[32];
	/**
	 * 0 
	 */
	NK_Int channel;
	/**
	 * 
	 */
	NK_Int dBm, sdBm;
	/**
	 * 
	 */
	NK_Int age;

	/**
	 *  ESSID
	 */
	NK_Char essid[128];

	/**
	 *  PSK
	 */
	NK_Char psk[32];

} NK_WiFiHotSpot;


/**
 *  NK_WiFiHotSpot 
 */
#define NK_N1_WIFI_HOTSPOT_DUMP(__HotSpot) \
	do{\
		NK_TermTable Table;\
		NK_TermTbl_BeginDraw(&Table, "N1 Hot Spot", 64, 4);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "BSSID", "%s", (__HotSpot)->bssid);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Channel", "%d", (__HotSpot)->channel);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "dBm / SdBm", "%d / %d", (__HotSpot)->dBm, (__HotSpot)->sdBm);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "Age", "%d", (__HotSpot)->age);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "ESSID", "%s", (__HotSpot)->essid);\
		NK_TermTbl_PutKeyValue(&Table, NK_True, "PSK", "%s", (__HotSpot)->psk);\
		NK_TermTbl_EndDraw(&Table);\
	} while(0)


NK_CPP_EXTERN_END
#endif /* NK_N1_DEF_H_ */
