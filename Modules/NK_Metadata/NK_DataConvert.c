#include "NK_Export.h"
#include "NK_DataConvert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <NkUtils/types.h>
#include <NkUtils/assert.h>
#include <NkEmbedded/logv2.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/stdlib.h>
#include <NkUtils/cjson2struct.h>
#include <NkUtils/json.h>


#define IMPLEMENT_CONVET_INIT() \
    NK_JSON *obj = NK_Nil, *json_obj = NK_Nil;\
	NK_EXPECT_RETURN_VAL(NK_Nil != szJson, -1);\
	obj = NK_JSON_Parse(NK_DEF_MEMALLOC(), szJson);\
	NK_EXPECT_RETURN_VAL(NK_Nil != obj, -1);\
	json_obj = obj;  \
	memset(stData, 0, sizeof(*stData)); \
	json_obj = nk_json_strimToLeafObj(obj); \
	NK_EXPECT_RETURN_VAL(NK_Nil != json_obj, -1);

#define IMPLEMENT_CONVET_DEINIT() \
	NK_JSON_Free(&obj);

static NK_JSON* nk_json_strimToLeafObj(NK_JSON *obj)
{
	NK_JSON *child = obj;
	while (child)
	{
		NK_JSON *son = NK_JSON_GetChild(child);
		if (son == NK_Nil || NK_JSON_GetChild(son) == NK_Nil)
		{
			break;
		}
		child = son;
	}
	return child;
}

NK_Int
NK_SchJsonToStruct(char *szJson, stTimeSch *pstData, NK_Int nDataSize)
{
    NK_Int ret = -1;
    NK_Int ii = 0;
    NK_SSize nSize = 0;
    NK_SSize nDataNum = 0;
    stStrTimeSch stStrSch;
    NK_JSON *json_obj = NK_Nil;
    NK_EXPECT_RETURN_VAL(NK_Nil != pstData, -1);

    json_obj = NK_JSON_Parse(NK_DEF_MEMALLOC(), szJson);
    NK_EXPECT_RETURN_VAL(NK_Nil != json_obj, -1);

    nDataNum = nDataSize / sizeof(stTimeSch);
    nSize = NK_JSON_ArraySize(json_obj);

    for (ii = 0; (ii < nDataNum) && (ii < nSize); ii++)
    {
        NK_JSON *arrObj = NK_JSON_ArrayOf(json_obj, ii);
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != arrObj, __exit);
        memset(&stStrSch, 0, sizeof(stStrSch));
        s2j_struct_get_basic_element(&stStrSch, arrObj, string, Weekday);
        s2j_struct_get_basic_element(&stStrSch, arrObj, string, BeginTime);
        s2j_struct_get_basic_element(&stStrSch, arrObj, string, EndTime);

        if (0 < strnlen(stStrSch.Weekday, sizeof(stStrSch.Weekday)))
        {
            schedule_str2weekday(stStrSch.Weekday, &pstData[ii].nWeekday);
        }
        if (0 < strnlen(stStrSch.BeginTime, sizeof(stStrSch.BeginTime)))
        {
            time_str2second(stStrSch.BeginTime, &pstData[ii].nBeginTime);
        }
        if (0 < strnlen(stStrSch.EndTime, sizeof(stStrSch.EndTime)))
        {
            time_str2second(stStrSch.EndTime, &pstData[ii].nEndTime);
        }
    }

    ret = 0;

__exit:
    NK_JSON_Free(&json_obj);
    return ret;
}
