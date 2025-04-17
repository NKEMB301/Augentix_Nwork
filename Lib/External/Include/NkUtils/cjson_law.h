/*
 *  cjson  NK_Allocator  JSON 
 * 
 *
*/

#include <NkUtils/allocator.h>


#ifndef __CJSON_H_
#define __CJSON_H_
NK_CPP_EXTERN_BEGIN

/* cjson Types: */
#define cjson_False 0
#define cjson_True 1
#define cjson_NULL 2
#define cjson_Number 3
#define cjson_String 4
#define cjson_Array 5
#define cjson_Object 6
#define cjson_DFloat 7

#define cjson_IsReference 256

/* The cjson structure: */
typedef struct cjson {

	NK_Object Object;
	NK_Allocator *Alloctr;

	/**
	 * 
	 */
	NK_PChar stringify;

	struct cjson *next,*prev;	/* next/prev allow you to walk array/object chains. Alternatively, use GetArraySize/GetArrayItem/GetObjectItem */
	struct cjson *child;		/* An array or object item will have a child pointer pointing to a chain of the items in the array/object. */
	struct cjson *parent;

	int type;					/* The type of the item, as above. */

	char *valuestring;			/* The item's string, if type==cjson_String */
	int valueint;				/* The item's number, if type==cjson_Number */
	NK_DFloat valuedouble;			/* The item's number, if type==cjson_Number */

	char *string;				/* The item's name string, if this item is the child of, or is in the list of subitems of an object. */
} cjson;


/* Supply a block of JSON, and this returns a cjson object you can interrogate. Call cjson_Delete when finished. */
extern cjson *cjson_Parse(NK_Allocator *Alloctr, const char *value);
/* Render a cjson entity to text for transfer/storage. Free the char* when finished. */
extern char  *cjson_Print(cjson *item);
/* Render a cjson entity to text for transfer/storage without any formatting. Free the char* when finished. */
extern char  *cjson_PrintUnformatted(cjson *item);
/* Delete a cjson entity and all subentities. */
extern void   cjson_Delete(cjson *c);

/* Returns the number of items in an array (or object). */
extern int	  cjson_GetArraySize(cjson *array);
/* Retrieve item number "item" from array "array". Returns NULL if unsuccessful. */
extern cjson *cjson_GetArrayItem(cjson *array,int item);
/* Get item "string" from object. Case sensitive. */
extern cjson *cjson_GetObjectItem(cjson *object,const char *string);
/* Get item "string" from object. Case insensitive. */
extern cjson *cjson_CaseGetObjectItem(cjson *object,const char *string);

/* For analysing failed parses. This returns a pointer to the parse error. You'll probably need to look a few chars back to make sense of it. Defined when cjson_Parse() returns 0. 0 when cjson_Parse() succeeds. */
extern const char *cjson_GetErrorPtr(void);

/* These calls create a cjson item of the appropriate type. */
extern cjson *cjson_CreateNull(NK_Allocator *Alloctr);
extern cjson *cjson_CreateTrue(NK_Allocator *Alloctr);
extern cjson *cjson_CreateFalse(NK_Allocator *Alloctr);
extern cjson *cjson_CreateBool(NK_Allocator *Alloctr, int b);
extern cjson *cjson_CreateNumber(NK_Allocator *Alloctr, NK_DFloat num);
extern cjson *cjson_CreateDFloat(NK_Allocator *Alloctr, NK_DFloat num);
extern cjson *cjson_CreateString(NK_Allocator *Alloctr, const char *string);
extern cjson *cjson_CreateArray(NK_Allocator *Alloctr);
extern cjson *cjson_CreateObject(NK_Allocator *Alloctr);

/* These utilities create an Array of count items. */
extern cjson *cjson_CreateIntArray(NK_Allocator *Alloctr, const NK_Int *numbers,int count);
extern cjson *cjson_CreateFloatArray(NK_Allocator *Alloctr, const NK_Float *numbers,int count);
extern cjson *cjson_CreateDoubleArray(NK_Allocator *Alloctr, const NK_DFloat *numbers,int count);
extern cjson *cjson_CreateStringArray(NK_Allocator *Alloctr, const NK_PChar *strings,int count);

/* Append item to the specified array/object. */
extern void cjson_AddItemToArray(cjson *array, cjson *item);
extern void cjson_AddItemToArrayExTop(cjson *array, cjson *item);
extern void cjson_AddItemToArrayExNext(cjson *array, cjson *prev, cjson *item);
extern void	cjson_AddItemToObject(cjson *object,const char *string,cjson *item);
/* Append reference to item to the specified array/object. Use this when you want to add an existing cjson to a new cjson, but don't want to corrupt your existing cjson. */
extern void cjson_AddItemReferenceToArray(cjson *array, cjson *item);
extern void	cjson_AddItemReferenceToObject(cjson *object,const char *string,cjson *item);

/* Remove/Detatch items from Arrays/Objects. */
extern cjson *cjson_DetachItemFromArray(cjson *array,int which);
extern void   cjson_DeleteItemFromArray(cjson *array,int which);
extern cjson *cjson_DetachItemFromObject(cjson *object,const char *string);
extern void   cjson_DeleteItemFromObject(cjson *object,const char *string);

extern cjson *cjson_CaseDetachItemFromObject(cjson *object,const char *string);
extern void   cjson_CaseDeleteItemFromObject(cjson *object,const char *string);

/* Update array items. */
extern void cjson_ReplaceItemInArray(cjson *array,int which,cjson *newitem);
extern void cjson_ReplaceItemInObject(cjson *object,const char *string,cjson *newitem);
extern void cjson_CaseReplaceItemInObject(cjson *object,const char *string,cjson *newitem);
extern void cjson_ReplaceItem(cjson *object, cjson *item);

/* Duplicate a cjson item */
extern cjson *cjson_Duplicate(NK_Allocator *Alloctr, cjson *item,int recurse);
/* Duplicate will create a new, identical cjson item to the one you pass, in new memory that will
need to be released. With recurse!=0, it will duplicate any children connected to the item.
The item->next and ->prev pointers are always zero on return from Duplicate. */

/* ParseWithOpts allows you to require (and check) that the JSON is null terminated, and to retrieve the pointer to the final byte parsed. */
extern cjson *cjson_ParseWithOpts(NK_Allocator *Alloctr, const char *value,const char **return_parse_end,int require_null_terminated);

extern void cjson_Minify(char *json);

/* Macros for creating things quickly. */
#define cjson_AddNullToObject(object,name)		cjson_AddItemToObject(object, name, cjson_CreateNull(object->Alloctr))
#define cjson_AddTrueToObject(object,name)		cjson_AddItemToObject(object, name, cjson_CreateTrue(object->Alloctr))
#define cjson_AddFalseToObject(object,name)		cjson_AddItemToObject(object, name, cjson_CreateFalse(object->Alloctr))
#define cjson_AddBoolToObject(object,name,b)	cjson_AddItemToObject(object, name, cjson_CreateBool(object->Alloctr, b))
#define cjson_AddNumberToObject(object,name,n)	cjson_AddItemToObject(object, name, cjson_CreateNumber(object->Alloctr, n))
#define cjson_AddStringToObject(object,name,s)	cjson_AddItemToObject(object, name, cjson_CreateString(object->Alloctr, s))

/* When assigning an integer value, it needs to be propagated to valuedouble too. */
//#define cjson_SetIntValue(object,val)			((object)?(object)->valueint=(object)->valuedouble=(val):(val))
#define cjson_SetNumberValue(object,val)		((object)?(object)->valueint=(object)->valuedouble=(val):(val))

/* Macro for iterating over an array */
#define cjson_ArrayForEach(pos, head)			for(pos = (head)->child; pos != NULL; pos = pos->next)

/* malloc/free objects using the malloc/free functions that have been set with cJSON_InitHooks */
void cjson_SetDefaultMemHook(NK_Allocator *Alloctr);
void *cjson_Malloc(int sz);
void cjson_Free(void* __ptr);

cjson *cjson_CovertToNumberObj(cjson *obj, int type);



NK_CPP_EXTERN_END
#endif
