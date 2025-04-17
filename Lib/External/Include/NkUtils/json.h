/**
 * JSON 
 */

#include <NkUtils/allocator.h>

#ifndef NK_UTILS_JSON_H_
#define NK_UTILS_JSON_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  JSON 
 */
typedef enum Nk_JSONType
{
	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_UNDEF		= (-1),

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_NULL,

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_BOOLEAN,

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_NUMBER,

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_STRING,

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_ARRAY,

	/**
	 * 
	 */
	NK_JS_OBJ_TYPE_OBJECT,

} NK_JSONType;


/**
 * JSON 
 */
typedef struct Nk_JSON
{
	/**
	 * 
	 */
	NK_Object Object;

} NK_JSON;

/**
 * @brief
 *   JSON 
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] text
 *  
 *
 * @retval JSON 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_JSON *
NK_JSON_Parse(NK_Allocator *Alloctr, const NK_Char* text);

/**
 * @macro
 *  
 */
#define NK_JSON_ParseText NK_JSON_Parse

/**
 * @brief
 *   JSON \n
 *  \n
 *  
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] Obj
 *  JSON 
 *
 * @retval  JSON 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_JSON *
NK_JSON_Duplicate(NK_Allocator *Alloctr, NK_JSON *Obj);

/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj_r
 *  JSON 
 *
 * @retval 0
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_JSON_Free(NK_JSON **Obj_r);

/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_Allocator *
NK_JSON_Allocator(NK_JSON *Obj);


/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @retval JSON 
 *  @ref NK_JSONType
 */
NK_API NK_JSONType
NK_JSON_TypeOf(NK_JSON *Obj);

/**
 * @macro
 *  
 */
#define NK_JSON_SelfType NK_JSON_TypeOf


/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_PChar
NK_JSON_KeyOf(NK_JSON *Obj);

/**
 * @macro
 *  
 */
#define NK_JSON_Key NK_JSON_KeyOf

NK_Boolean NK_JSON_CheckBoolean(NK_JSON *Obj);

/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] def
 *  
 *
 * @retval 
 *  
 *
 * @retval @ref def
 *   @ref def 
 */
NK_API NK_Boolean
NK_JSON_GetBoolean(NK_JSON *Obj, NK_Boolean def);

/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] def
 *  
 *
 * @retval 
 *  
 *
 * @retval @ref def
 *   @ref def 
 */
NK_API NK_DFloat
NK_JSON_GetNumber(NK_JSON *Obj, NK_DFloat def);

/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] def
 *  
 *
 * @retval 
 *  
 *
 * @retval @ref def
 *   @ref def 
 */
NK_API NK_PChar
NK_JSON_GetString(NK_JSON *Obj, NK_PChar def);



/**
 *  JSON 
 *
 */
NK_API NK_SSize
NK_JSON_ArraySize(NK_JSON *Array);


NK_API NK_JSON *
NK_JSON_Parent(NK_JSON *Obj);

/**
 * 
 */
NK_API NK_JSON *
NK_JSON_ArrayOf(NK_JSON *Array, NK_Size which);

/**
 * @macro
 *  
 */
#define NK_JSON_IndexOf NK_JSON_ArrayOf

/**
 * 
 */
NK_API NK_JSON *
NK_JSON_IndexOfName(NK_JSON *Obj, NK_PChar key);

/**
* 
*/
NK_API NK_JSON *
NK_JSON_CaseIndexOfName(NK_JSON *Obj, NK_PChar key);

/**
 * @brief
 *  
 */
NK_API NK_JSON *
NK_JSON_IndexOfCaseName(NK_JSON *Obj, NK_PChar key);



/**
 *  JSON 
 *
 * @param[in]			Alloctr			
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateNull(NK_Allocator *Alloctr);

/**
 *  JSON 
 *
 * @param[in]			Alloctr			
 * @param[in]			b				 True  False
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateBoolean(NK_Allocator *Alloctr, NK_Boolean b);


/**
 *
 * @param[in]			Alloctr			
 * @param number
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateNumber(NK_Allocator *Alloctr, NK_DFloat number);

/**
 *
 * @param[in]			Alloctr			
 * @param number
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateUllNumber(NK_Allocator *Alloctr, NK_UInt64 number);

/**
 *
 * @param[in]			Alloctr			
 * @param number
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreatellNumber(NK_Allocator *Alloctr, NK_Int64 number);


/**
 *
 * @param[in]			Alloctr			
 * @param str
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateString(NK_Allocator *Alloctr, NK_PChar str);


/**
 *
 * @param[in]			Alloctr			
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateArray(NK_Allocator *Alloctr);


/**
 *
 * @param[in]			Alloctr			
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateObject(NK_Allocator *Alloctr);


/**
 *
 * @param[in]			Alloctr			
 * @param numbers
 * @param len
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateIntArray(NK_Allocator *Alloctr, NK_Int *numbers, NK_Size len);


/**
 *
 * @param[in]			Alloctr			
 * @param numbers
 * @param len
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateFloatArray(NK_Allocator *Alloctr, NK_Float *numbers, NK_Size len);


/**
 *
 * @param[in]			Alloctr			
 * @param numbers
 * @param len
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateDFloatArray(NK_Allocator *Alloctr, NK_DFloat *numbers, NK_Size len);


/**
 *
 * @param[in]			Alloctr			
 * @param strings
 * @param len
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_CreateStringArray(NK_Allocator *Alloctr, NK_PChar *strings, NK_Size len);


/**
 *
 * @param Array
 * @param Item
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_AddItemToArray(NK_JSON *Array, NK_JSON *Item);


/**
 * @brief
 *   JSON \n
 *   JSON  @ref key \n
 *  \n
 *  
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] key
 *  JSON 
 *
 * @param[in] Item
 *   JSON 
 *
 * @retval JSON 
 *  \n
 *
 * @retval Nil
 * 	\n
 *
 */
NK_API NK_JSON *
NK_JSON_AddItemToObject(NK_JSON *Obj, NK_PChar key, NK_JSON *Item);

/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_AddNullToObject(NK_JSON *Obj, NK_PChar key);


/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 * @param b
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_AddBooleanToObject(NK_JSON *Obj, NK_PChar key, NK_Boolean b);


/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 * @param number
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_AddNumberToObject(NK_JSON *Obj, NK_PChar key, NK_DFloat number);


/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 * @param str
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_AddStringToObject(NK_JSON *Obj, NK_PChar key, NK_PChar str);

/**
 *
 * @param Array
 * @param which
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_DetachItemFromArray(NK_JSON *Array, NK_Size which);


/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 *
 * @return	
 */
NK_API NK_JSON *
NK_JSON_DetachItemFromObject(NK_JSON *Obj, NK_PChar key);

/**
 *
 * @param Array
 * @param which
 *
 * @return	 0 -1
 */
NK_API NK_Int
NK_JSON_DropItemFromArray(NK_JSON *Array, NK_Size which);


/**
 *
 * @param[in]			Obj				JSON 
 * @param key
 *
 * @return	 0 -1
 */
NK_API NK_Int
NK_JSON_DropItemFromObject(NK_JSON *Obj, NK_PChar key);


/**
 *
 * @param Array
 * @param which
 * @param Item
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_SetItemInArray(NK_JSON *Array, NK_Size which, NK_JSON *Item);


/**
 * 
 *
 * @param[in]			Obj				JSON 
 * @param key
 * @param Item
 *
 * @return	 0 -1
 */
NK_API NK_JSON *
NK_JSON_SetItemInObject(NK_JSON *Obj, NK_PChar key, NK_JSON *Item);

/**
 * @brief
 *   JSON 
 */
NK_API NK_JSON *
NK_JSON_SetItem(NK_JSON *Obj, NK_JSON *Item);

/**
 * @brief
 *   JSON 
 */
NK_API NK_JSON *
NK_JSON_NextItem(NK_JSON *Obj);

/**
 * @brief
 *   JSON 
 */
NK_API NK_JSON *
NK_JSON_GetChild(NK_JSON *Obj);


/**
 * @brief
 *  
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] type
 *  
 *
 * @retval 0
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_JSON_ForceType(NK_JSON *Obj, NK_JSONType type);

/**
 * @macro
 *  JSON 
 */
#define NK_JS_PATH_MAX_LEN (128)

/**
 * @brief
 *   JSON \n
 *   @ref Item  Nil \n
 *  \n
 *   JSONPath  url
 *   .  [] \n
 *  \n
 *  store.book[0].title \n
 *  $.store[0].color \n
 *  $.store.persion[2][0][0] \n
 *  $.store.persion[(@.length-2)][(@.length-1)][0] \n
 *  $.store['bicycle'].color \n
 *  
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] jpath
 *  JSON  @ref NK_JS_PATH_MAX_LEN \n
 *
 * @retval JSON 
 *  
 *
 * @retval Nil
 *  
 *
 */
NK_API NK_JSON *
NK_JSON_QueryPath(NK_JSON *Obj, NK_PChar jpath);

/**
 * @brief
 *   JSON \n
 *  JSON  @ref NK_JSON_QueryPath()
 *
 * @param Obj [in]
 *  JSON 
 *
 * @param jpath [in]
 *  JSON  @ref NK_JS_PATH_MAX_LEN \n
 *
 * @param Item [in]
 *   Nil \n
 *  \n
 *
 * @return
 *   JSON @ref Item\n
 *   Nil
 *
 */
NK_API NK_JSON *
NK_JSON_ApplyPath(NK_JSON *Obj, NK_PChar jpath, NK_JSON *Item);

/**
 * @brief
 *   JSON \n
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] jpath
 *  JSON  @ref NK_JS_PATH_MAX_LEN \n
 *
 * @retval 0
 * 	
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_JSON_DropPath(NK_JSON *Obj, NK_PChar jpath);

/**
 * @brief
 *   JSON 
 *   @ref Obj  JSON 
 *   JSON  @ref NK_JSON_Free() 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] jpath
 *  JSON 
 *
 * @retval JSON 
 *   JSON  @ref NK_JSON_ArrayOf() \n
 *  
 *
 * @retval Nil
 *  
 */
NK_JSON *
NK_JSON_QueryCollection(NK_JSON *Obj, NK_PChar jpath);


/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *  
 */
#define NK_JSON_GetItemOnPath(__Obj, __jpath) \
	NK_JSON_QueryPath((__Obj), (__jpath))

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *   @ref __def
 */
#define NK_JSON_GetBooleanOnPath(__Obj, __jpath, __def) \
	NK_JSON_GetBoolean(NK_JSON_GetItemOnPath((__Obj), (__jpath)), (__def))

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *   @ref __def
 */
#define NK_JSON_GetNumberOnPath(__Obj, __jpath, __def) \
	NK_JSON_GetNumber(NK_JSON_GetItemOnPath((__Obj), (__jpath)), (__def))

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *   @ref __def
 */
#define NK_JSON_GetStringOnPath(__Obj, __jpath, __def) \
	NK_JSON_GetString(NK_JSON_GetItemOnPath((__Obj), (__jpath)), (__def))


/**
 * @brief
 *  \n
 *   @ref NK_JSON_QueryPath()
 * @details
 *  \n
 *   @ref NK_JSON_CreateObject() 
 *
 * @param Obj [in]
 *  JSON 
 *
 * @param jpath [in]
 *  JSON 
 *
 * @return
 *   JSON \n
 *   Nil
 */
NK_API NK_JSON *
NK_JSON_CreateItemOnPath(NK_JSON *Obj, const NK_PChar jpath);

/**
 * @brief
 *  \n
 *   @ref NK_JSON_CreateItemOnPath()
 *
 */
NK_API NK_JSON *
NK_JSON_CreateArrayOnPath(NK_JSON *Obj, const NK_PChar jpath);

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *  
 */
#define NK_JSON_SetItemOnPath(__Obj, __jpath, __Item) \
	NK_JSON_ApplyPath((__Obj), (__jpath), (__Item))

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *  
 */
#define NK_JSON_SetBooleanOnPath(__Obj, __jpath, __b) \
	do {\
		NK_JSON *__Bl = NK_JSON_CreateBoolean(NK_JSON_Allocator(__Obj), __b);\
		if (NK_Nil != __Bl) {\
			if (!NK_JSON_ApplyPath((__Obj), (__jpath), __Bl)) {\
				NK_JSON_Free(&__Bl);\
			}\
		}\
	} while (0)

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *  
 */
#define NK_JSON_SetNumberOnPath(__Obj, __jpath, __num) \
	do {\
		NK_JSON *__Num = NK_JSON_CreateNumber(NK_JSON_Allocator(__Obj), __num);\
		if (NK_Nil != __Num) {\
			if (!NK_JSON_ApplyPath((__Obj), (__jpath), __Num)) {\
				NK_JSON_Free(&__Num);\
			}\
		}\
	} while (0)

/**
 * @macro
 *  @ref NK_JSON_QueryPath() \n
 *  
 */
#define NK_JSON_SetStringOnPath(__Obj, __jpath, __str) \
	do {\
		NK_JSON *__Str = NK_JSON_CreateString(NK_JSON_Allocator(__Obj), __str);\
		if (NK_Nil != __Str) {\
			if (!NK_JSON_ApplyPath((__Obj), (__jpath), __Str)) {\
				NK_JSON_Free(&__Str);\
			}\
		}\
	} while (0)


/**
 * @brief
 *   JSON \n
 *   JSON \n
 *  
 *
 * @param[in,out] jsonp
 *  JSON 
 *
 * @return 0
 *  
 */
NK_API NK_Int
NK_JSON_Vacuum(NK_PChar jsonp);


/**
 * @brief
 *   JSON 
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] pretty
 *   True 
 *
 * @param[out] text
 *  
 *
 * @param[in,out] size
 *  
 *
 * @retval 0
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_JSON_ToText(NK_JSON *Obj, NK_Boolean pretty, NK_PChar text, NK_Size *size);

/**
 * @brief
 *   JSON \n
 *   @ref NK_JSON_ToText() \n
 *  
 *
 * @param[in] Obj
 *  JSON 
 *
 * @param[in] pretty
 *   True 
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_PChar
NK_JSON_Stringify(NK_JSON *Obj, NK_Boolean pretty);

/**
 * @brief
 *   JSON 
 * @details
 *   @ref Obj  JSON  @ref stack 
 *
 * @param Obj [in]
 *  JSON 
 * @param pretty [in]
 *   True 
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 *
 * @return
 *   @ref stack  -1
 *
 */
NK_API NK_SSize
NK_JSON_StringifyV2(NK_JSON *Obj, NK_Boolean pretty, NK_PChar stack, NK_Size stacklen);

/**
 * @macro
 *  JSON 
 */
NK_Void
NK_JSON_SortObject(NK_JSON *Obj);

/**
 * @brief
 *   Javascript 
 *
 *
 */
NK_API NK_SSize
NK_JSON_ToJSVar(NK_JSON *Obj, NK_PChar key, NK_PChar stack, NK_Size stacklen);


/**
 * @macro
 *  JSON 
 */
#define NK_JSON_FOREACH(__Obj, __Child) \
	for((__Child) = NK_JSON_ArrayOf((__Obj), 0); NK_Nil != (__Child); (__Child) = NK_JSON_NextItem((__Child)))

/**
 * @macro
 *   JSON 
 */
#define NK_JSON_EMPTY(__Obj) \
	do {\
		if (NK_Nil != (__Obj)) {\
			while (NK_JSON_ArraySize(__Obj) > 0) {\
				NK_JSON_DropItemFromArray((__Obj), 0);\
			}\
		}\
	} while (0)

/**
 * @brief
 *  \n
 *   JSON  @ref Alloctr \n
 *   JSON  @ref NK_JSON_Free() \n
 *   url
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] Objsrc
 *  
 *
 * @param[in] Objdst
 *  
 *
 * @retval JSON 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_JSON *
NK_JSON_CreatePatch(NK_Allocator *Alloctr, NK_JSON *Objsrc, NK_JSON *Objdst);

/**
 * @brief
 *  \n
 *   JSON  @ref Alloctr \n
 *   JSON  @ref NK_JSON_Free() \n
 *   url
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] Objsrc
 *  
 *
 * @param[in] Objdst
 *  
 *
 * @param[in] ballowadd
 *  
 *
 * @retval JSON 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_JSON *
NK_JSON_CreatePatch_ex(NK_Allocator *Alloctr, NK_JSON *Objsrc, NK_JSON *Objdst, NK_Boolean Allowadd);

/**
 * @brief
 *  \n
 *  @ref Patch \n
 *   @ref NK_JSON_Free() \n
 *   url
 *
 * @param[in] Obj
 *  
 *
 * @param[in] Patch
 *   @ref NK_JSON_CreatePatch() 
 *
 * @return
 */
NK_API NK_JSON *
NK_JSON_MergePatch(NK_JSON *Obj, NK_JSON *Patch);

/**
 * @brief
 *  \n
 *  @ref Patch \n
 *   @ref NK_JSON_Free() \n
 *   url
 *
 * @param[in] Obj
 *  
 *
 * @param[in] Patch
 *   @ref NK_JSON_CreatePatch() 
 *
 * @param[in] ballowadd
 *  
 *
 * @return
 */
NK_API NK_JSON *
NK_JSON_MergePatch_ex(NK_JSON *Obj, NK_JSON *Patch, NK_Boolean Allowadd);

NK_Int
NK_JSON_ToMap(NK_PChar name, NK_JSON *obj, NK_PVoid map);

NK_Int
NK_JSON_FromMap(NK_JSON *obj, NK_PVoid map);

NK_Int
NK_JSON_FromMap2(NK_JSON *obj, NK_PVoid map);

/**
 * @brief
 *  \n
 *  NK_JSON_CreatePatch  \n
 *
 * @param[in] patch
 *  
 *
 * @param[out] iArrBuf
 *  
 *
 * @param[in] iBufItems
 *  iArrBuf
 *
 * @return -1
 */
NK_API NK_Int
NK_JSON_GetChangeIdxFromPatch(NK_JSON *patch, NK_Int *iArrBuf, NK_Int iBufItems);


NK_JSON *
NK_JSON_UpdatePath(NK_JSON *Obj, NK_PChar jpath, NK_JSON *Item);


/**
 * @macro
 *  @ref NK_JSON_UpdatePath() \n
 *  
 *	
 */
int NK_JSON_UpdateStringOnPath(NK_JSON *__Obj, char *__jpath, char *__str);

NK_Int JSON_dump2(NK_JSON *obj);

/**
 * @brief
 *  p1cjson->stringp0cjson->string
 */
NK_API NK_Int
NK_JSON_CopyName(NK_JSON *p0, NK_JSON *p1);

/**
 * @brief
 *  cjson->string
 */
NK_Int
NK_JSON_SetName(NK_JSON *Obj, NK_PChar name);

NK_CPP_EXTERN_END
#endif /* NK_UTILS_JSON_H_ */
