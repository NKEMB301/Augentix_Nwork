


#include <NkUtils/types.h>
#include "NkUtils/macro.h"

#if !defined(NK_CJSON2STRUCT_H_)
# define NK_CJSON2STRUCT_H_
NK_CPP_EXTERN_BEGIN

#include "NkUtils/cjson_law.h"


#define S2J_STRUCT_GET_int_ELEMENT(to_struct, from_json, _element)         \
    do{                                                                     \
        cjson * json_temp = cjson_GetObjectItem((cjson*)from_json, #_element);      \
        if (json_temp)                                                      \
        {                                                                   \
            (to_struct)->_element = json_temp->valuedouble;                 \
        }                                                                   \
    }while(0)

#define S2J_STRUCT_GET_string_ELEMENT(to_struct, from_json, _element)       \
    do{                                                                     \
        cjson *json_temp = cjson_GetObjectItem((cjson*)from_json, #_element);       \
        if (json_temp)                                                      \
        {                                                                   \
            snprintf((to_struct)->_element, sizeof((to_struct)->_element), "%s", json_temp->valuestring);          \
        }                                                                   \
    }while(0)
    
#define S2J_STRUCT_GET_bool_ELEMENT(to_struct, from_json, _element)     \
    do{                                                                 \
        cjson *json_temp = cjson_GetObjectItem((cjson*)from_json, #_element);   \
        if (json_temp)                                                  \
        {                                                               \
            if (NK_STRCMP(json_temp->valuestring, "True") == NK_True)   \
            {                                                           \
                (to_struct)->_element = NK_True;                        \
            }                                                           \
            else                                                        \
            {                                                           \
                (to_struct)->_element = NK_False;                       \
            }                                                           \
        }                                                               \
    }while(0)
    
#define S2J_STRUCT_GET_uip_ELEMENT(to_struct, from_json, _element)  \
    do{                                                                 \
        cjson * json_temp = cjson_GetObjectItem((cjson*)from_json, #_element);  \
        if (json_temp)                                                  \
        {                                                               \
			unsigned int iIpTEmp[4] = {0,0, 0, 0}; \
			if (4 == sscanf(json_temp->valuestring, "%u.%u.%u.%u",               \
           		 &iIpTEmp[0], &iIpTEmp[1], &iIpTEmp[2], &iIpTEmp[3])) {       \
			(to_struct)->_element[0] = (NK_UInt8)iIpTEmp[0]; \
			(to_struct)->_element[1] = (NK_UInt8)iIpTEmp[1]; \
			(to_struct)->_element[2] = (NK_UInt8)iIpTEmp[2]; \
			(to_struct)->_element[3] = (NK_UInt8)iIpTEmp[3]; \
           	} \
			strncpy((to_struct)->sz## _element, json_temp->valuestring, sizeof((to_struct)->sz## _element));			\
        }                                                               \
    }while(0)

//uip2
#define S2J_STRUCT_GET_uip2_ELEMENT(to_struct, from_json, _element)  \
    do{                                                                 \
        cjson * json_temp = cjson_GetObjectItem((cjson*)from_json, #_element);  \
        if (json_temp)                                                  \
        {                                                               \
            unsigned int iIpTEmp[4] = {0,0, 0, 0}; \
            if (4 == sscanf(json_temp->valuestring, "%u.%u.%u.%u",               \
                 &iIpTEmp[0], &iIpTEmp[1], &iIpTEmp[2], &iIpTEmp[3])) {       \
            (to_struct)->_element[0] = (NK_UInt8)iIpTEmp[0]; \
            (to_struct)->_element[1] = (NK_UInt8)iIpTEmp[1]; \
            (to_struct)->_element[2] = (NK_UInt8)iIpTEmp[2]; \
            (to_struct)->_element[3] = (NK_UInt8)iIpTEmp[3]; \
            } \
        }                                                               \
    }while(0)

#define S2J_STRUCT_GET_umac_ELEMENT(to_struct, from_json, _element) \
        do{ \
            cjson * json_temp = cjson_GetObjectItem((cjson*)from_json, #_element); \
            if(json_temp){\
				unsigned int iMacTEmp[6] = {0,0, 0, 0, 0, 0};\
                if (6 == sscanf(json_temp->valuestring, "%02x:%02x:%02x:%02x:%02x:%02x", \
               		 &iMacTEmp[0], &iMacTEmp[1], &iMacTEmp[2], &iMacTEmp[3], &iMacTEmp[4], &iMacTEmp[5])) \
               	{\
					  (to_struct)->_element[0] = (NK_UInt8)iMacTEmp[0]; \
					  (to_struct)->_element[1] = (NK_UInt8)iMacTEmp[1]; \
					  (to_struct)->_element[2] = (NK_UInt8)iMacTEmp[2]; \
					  (to_struct)->_element[3] = (NK_UInt8)iMacTEmp[3]; \
					  (to_struct)->_element[4] = (NK_UInt8)iMacTEmp[4]; \
					  (to_struct)->_element[5] = (NK_UInt8)iMacTEmp[5]; \
                } \
            } \
          }while(0)


#define S2J_STRUCT_GET_double_ELEMENT(to_struct, from_json, _element) \
    do{                                                                 \
        cjson * json_temp = cjson_GetObjectItem((cjson*)from_json, #_element); \
        if (json_temp)                                                  \
        {                                                               \
            (to_struct)->_element = json_temp->valuedouble;             \
         }                                                               \
    }while(0)

#define S2J_STRUCT_ARRAY_GET_int_ELEMENT(to_struct, from_json, _element, index) \
    (to_struct)->_element[index] = from_json->valueint;

#define S2J_STRUCT_ARRAY_GET_double_ELEMENT(to_struct, from_json, _element, index) \
    (to_struct)->_element[index] = from_json->valuedouble;

#define S2J_STRUCT_ARRAY_GET_umac_ELEMENT(to_struct, from_json, _element, index) \
    do { \
        if(from_json) { \
            unsigned int iMacTemp[6] = {0, 0, 0, 0, 0, 0};\
            if (6 == sscanf(from_json->valuestring, "%02x:%02x:%02x:%02x:%02x:%02x", \
           		 &iMacTemp[0], &iMacTemp[1], &iMacTemp[2], &iMacTemp[3], &iMacTemp[4], &iMacTemp[5])) \
           	{\
				  (to_struct)->_element[index][0] = (NK_UInt8)iMacTemp[0]; \
				  (to_struct)->_element[index][1] = (NK_UInt8)iMacTemp[1]; \
				  (to_struct)->_element[index][2] = (NK_UInt8)iMacTemp[2]; \
				  (to_struct)->_element[index][3] = (NK_UInt8)iMacTemp[3]; \
				  (to_struct)->_element[index][4] = (NK_UInt8)iMacTemp[4]; \
				  (to_struct)->_element[index][5] = (NK_UInt8)iMacTemp[5]; \
            } \
        } \
    }while(0)

#define S2J_STRUCT_ARRAY_GET_ELEMENT(to_struct, from_json, type, _element, index) \
    S2J_STRUCT_ARRAY_GET_##type##_ELEMENT(to_struct, from_json, _element, index)

#define S2J_JSON_SET_int_ELEMENT(to_json, from_struct, _element) \
    cjson_AddNumberToObject(to_json, #_element, (from_struct)->_element);

#define S2J_JSON_SET_double_ELEMENT(to_json, from_struct, _element) \
    cjson_AddNumberToObject(to_json, #_element, (from_struct)->_element);

#define S2J_JSON_SET_string_ELEMENT(to_json, from_struct, _element) \
    cjson_AddStringToObject(to_json, #_element, (from_struct)->_element);

#define S2J_JSON_ARRAY_SET_int_ELEMENT(to_json, from_struct, _element, index) \
    cjson_AddItemToArray(to_json, cjson_CreateNumber(NK_DEF_MEMALLOC(), (from_struct)->_element[index]));

#define S2J_JSON_ARRAY_SET_double_ELEMENT(to_json, from_struct, _element, index) \
    cjson_AddItemToArray(to_json, cjson_CreateNumber(NK_DEF_MEMALLOC(), (from_struct)->_element[index]));

#define S2J_JSON_ARRAY_SET_string_ELEMENT(to_json, from_struct, _element, index) \
    cjson_AddItemToArray(to_json, cjson_CreateString(NK_DEF_MEMALLOC(), (from_struct)->_element[index]));

#define S2J_JSON_ARRAY_SET_umac_ELEMENT(to_json, from_struct, _element, index) \
    do{ \
            char szmac[32]; \
            snprintf(szmac, sizeof(szmac), "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx", (from_struct)->_element[index][0], (from_struct)->_element[index][1], (from_struct)->_element[index][2], (from_struct)->_element[index][3], (from_struct)->_element[index][4], (from_struct)->_element[index][5]); \
            cjson_AddItemToArray(to_json, cjson_CreateString(NK_DEF_MEMALLOC(), szmac)); \
      }while(0)

#define S2J_JSON_ARRAY_SET_ELEMENT(to_json, from_struct, type, _element, index) \
    S2J_JSON_ARRAY_SET_##type##_ELEMENT(to_json, from_struct, _element, index)

#define S2J_JSON_SET_uip_ELEMENT(to_json, from_struct, _element)  \
    do{                                                                 \
        char szIP[16]; \
        snprintf(szIP, sizeof(szIP), "%hhu.%hhu.%hhu.%hhu", (from_struct)->_element[0], (from_struct)->_element[1], (from_struct)->_element[2], (from_struct)->_element[3]); \
        cjson_AddStringToObject(to_json, #_element, szIP); \
    }while(0)

#define S2J_JSON_SET_umac_ELEMENT(to_json, from_struct, _element) \
    do{ \
        char szIP[32]; \
        snprintf(szIP, sizeof(szIP), "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx", (from_struct)->_element[0], (from_struct)->_element[1], (from_struct)->_element[2], (from_struct)->_element[3], (from_struct)->_element[4], (from_struct)->_element[5]); \
        cjson_AddStringToObject(to_json, #_element, szIP); \
      }while(0)

#define S2J_JSON_SET_bool_ELEMENT(to_json, from_struct, _element)     \
    do{                                                                 \
        if((from_struct)->_element){ \
            cjson_AddStringToObject(to_json, #_element, "True"); \
        }else{ \
            cjson_AddStringToObject(to_json, #_element, "False"); \
        } \
    }while(0)

#define S2J_CREATE_JSON_OBJECT(json_obj) \
    cjson *json_obj = cjson_CreateObject(NK_DEF_MEMALLOC());

#define S2J_DELETE_JSON_OBJECT(json_obj) \
    cjson_Delete(json_obj);

#define S2J_JSON_SET_BASIC_ELEMENT(to_json, from_struct, type, _element) \
    S2J_JSON_SET_##type##_ELEMENT(to_json, from_struct, _element)

#define S2J_JSON_SET_ARRAY_ELEMENT(to_json, from_struct, type, _element, size) \
    do{                                                                             \
        cjson *array;                                                               \
        size_t index = 0;                                                           \
        array = cjson_CreateArray(NK_DEF_MEMALLOC());                               \
        if (array)                                                                  \
        {                                                                           \
            while (index < size)                                                    \
            {                                                                       \
                S2J_JSON_ARRAY_SET_ELEMENT(array, from_struct, type, _element, index); \
                index += 1; \
            }                                                                       \
            cjson_AddItemToObject(to_json, #_element, array);                       \
        }                                                                           \
    }while(0)

#define S2J_JSON_SET_STRUCT_ELEMENT(to_json,  from_struct, type, _element)  \
    do{                                                                     \
        cjson *child_json = cjson_CreateObject(NK_DEF_MEMALLOC());          \
        if (child_json)                                                     \
        {                                                                   \
            cjson_AddItemToObject(to_json, #_element, child_json);          \
        }                                                                   \
    }while(0)

#define S2J_CREATE_STRUCT_OBJECT(struct_obj, type)      \
    do{                                                 \
        type *struct_obj = cjson_Malloc(sizeof(type)); \
        if (struct_obj)                                 \
        {                                               \
            memset(struct_obj, 0, sizeof(type));        \
        }                                               \
    }while(0)
    

#define S2J_DELETE_STRUCT_OBJECT(struct_obj) \
    cjson_Free(struct_obj);

#define S2J_STRUCT_GET_BASIC_ELEMENT(to_struct, from_json, type, _element) \
    S2J_STRUCT_GET_##type##_ELEMENT(to_struct, from_json, _element)

#define S2J_STRUCT_GET_ARRAY_ELEMENT(to_struct, from_json, type, _element)  \
    do{                                                                         \
        cjson *array, *array_element;                                           \
        size_t index = 0, size = 0;                                             \
        array = cjson_GetObjectItem((cjson*)from_json, #_element);                      \
        if (array)                                                              \
        {                                                                       \
            size = cjson_GetArraySize(array);                                   \
            while (index < size)                                                \
            {                                                                   \
                array_element = cjson_GetArrayItem(array, index);               \
                if (array_element)                                              \
                {                                                               \
                    S2J_STRUCT_ARRAY_GET_ELEMENT(to_struct, array_element, type, _element, index); \
                    index += 1; \
                }                                                               \
            }                                                                   \
        }                                                                       \
    }while(0)

//#define S2J_STRUCT_GET_STRUCT_ELEMENT(child_json, from_json, _element) 
//    child_json = cjson_GetObjectItem(from_json, #_element);





/*
API
*/
	/* struct2json software version number */
#define S2J_SW_VERSION                "1.0.3"
	
	/* Create JSON object */
#define s2j_create_json_obj(json_obj) \
		S2J_CREATE_JSON_OBJECT(json_obj)
	
	/* Delete JSON object */
#define s2j_delete_json_obj(json_obj) \
		S2J_DELETE_JSON_OBJECT(json_obj)
	
	/* Set basic type element for JSON object */
#define s2j_json_set_basic_element(to_json, from_struct, type, element) \
		S2J_JSON_SET_BASIC_ELEMENT(to_json, from_struct, type, element)
	
	/* Set array type element for JSON object */
#define s2j_json_set_array_element(to_json, from_struct, type, element, size) \
		S2J_JSON_SET_ARRAY_ELEMENT(to_json, from_struct, type, element, size)
	
	/* Set child structure type element for JSON object */
#define s2j_json_set_struct_element(to_json, from_struct, type, element) \
		S2J_JSON_SET_STRUCT_ELEMENT(to_json, from_struct, type, element)
	
	/* Create structure object */
#define s2j_create_struct_obj(struct_obj, type) \
		S2J_CREATE_STRUCT_OBJECT(struct_obj, type)
	
	/* Delete structure object */
#define s2j_delete_struct_obj(struct_obj) \
		S2J_DELETE_STRUCT_OBJECT(struct_obj)
	
	/* Get basic type element for structure object */
#define s2j_struct_get_basic_element(to_struct, from_json, type, element) \
		S2J_STRUCT_GET_BASIC_ELEMENT(to_struct, from_json, type, element)
	
	/* Get array type element for structure object */
#define s2j_struct_get_array_element(to_struct, from_json, type, element) \
		S2J_STRUCT_GET_ARRAY_ELEMENT(to_struct, from_json, type, element)
	
	/* Get child structure type element for structure object */
//#define s2j_struct_get_struct_element(to_struct, child_json, from_json, type, element) 
//		S2J_STRUCT_GET_STRUCT_ELEMENT(to_struct, child_json, from_json, type, element)


NK_CPP_EXTERN_END
#endif /* NK_CJSON2STRUCT_H_ */

