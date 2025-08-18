#include <time.h>
#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include "NkUtils/json.h"
#include "NkUtils/assert.h"
#include "NkUtils/string.h"
#include "NkUtils/md5.h"
#include "NkEmbedded/stdlib.h"
#include "NkEmbedded/logv2.h"
#include "NkEmbedded/mem_allocator.h"
#include "../../../Include/Modules/NK_Apis/APIS_Struct.h"
#include "../../../Include/Modules/NK_Config/NK_Config_Video.h"
// #include "../../../Include/Modules/NK_Apis/nk_arc_cfg.h"

static struct NK_PrivatedFastCfg
{
    char        szTemplatePath[512];
    char        szOdmPath[512];
} s_Singleton, *s_PSingleton = NK_Nil;

static NK_JSON* _fastcfg_load_json_file(char *filepath)
{
    NK_JSON *tempObj = NK_Nil;
    char *pbuf = NK_Nil;

    NK_EXPECT_RETURN_VAL(filepath != NK_Nil, NK_Nil);

    if (NK_HasFile(filepath) == NK_FALSE)
    {
        goto __fail_exit;
    }

    /* & */
    int fileSize = NK_ReadFile2Buffer(filepath, &pbuf);
    if (fileSize <= 0) {
        NK_LogV2()->error("Open Product:%s Failed", filepath);
        goto __fail_exit;
    }

    tempObj = NK_JSON_Parse(NK_DEF_MEMALLOC(), pbuf);
    if (tempObj == NK_Nil)
    {
        NK_LogV2()->error("Open Product:%s failed", filepath);
        goto __fail_exit;
    }
    if (pbuf)
    {
        NK_FREE(pbuf);
    }

    return tempObj;

__fail_exit:
    if (pbuf)
    {
        NK_FREE(pbuf);
    }
    if (tempObj)
    {
        NK_JSON_Free(&tempObj);
    }
    NK_LogV2()->error("Parse Product:%s failed", filepath);
    return NK_Nil;
}

//--anary--
static NK_Int _fastcfg_replace_json_path(NK_PChar k, NK_PChar kreplace)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != k, -1);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != kreplace, -1);

    NK_Char temp[128-4] = {0};
    NK_Int temp_index = 0;

    while (k[0]) {
        if ('/' == k[0]) {
            // Find the next '/' or end of string
            const NK_PChar next_slash = strchr(k + 1, '/');
            NK_Int copy_len;
            
            if (next_slash) {
                copy_len = next_slash - (k + 1);
            } else {
                copy_len = strnlen(k + 1, sizeof(k + 1));
            }

            // Copy the segment between slashes
            if (copy_len > 0 && copy_len < sizeof(temp)) {
                strncpy(temp, k + 1, copy_len);
                temp[copy_len] = '\0';
                
                if (NK_IsStringNumber(temp)) {
                    kreplace[0] = '[';
                    kreplace++;
                    strncpy(kreplace, temp, copy_len);
                    kreplace += copy_len;
                    kreplace[0] = ']';
                    kreplace++;
                    k += copy_len + 1;
                } else {
                    kreplace[0] = '.';
                    kreplace++;
                    k++;
                }
            } else {
                kreplace[0] = '.';
                kreplace++;
                k++;
            }
        }
        else {
            kreplace[0] = k[0];
            kreplace++;
            k++;
        }
    }

    *kreplace = '\0'; // Ensure null termination
    return 0;
}

// static NK_Int _fastcfg_replace_json_path(NK_PChar k, NK_PChar kreplace)
// {
//     NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != k, -1);
//     NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != kreplace, -1);

//     NK_Char temp[128-4] = {0, };

//     while (k[0]) {
//         if ('/' == k[0]) {
//             if (1 == (k + 1, "%123[^/]", temp) && (NK_IsStringNumber(temp))) {
//                 kreplace[0] = '[';
//                 kreplace++;
//                 strncpy(kreplace, temp, strnlen(temp, sizeof(temp)));
//                 kreplace += strnlen(temp, sizeof(temp));
//                 kreplace[0] = ']';
//                 kreplace++;
//                 k += strnlen(temp, sizeof(temp));
//                 k++;
//             }
//             else {
//                 kreplace[0] = '.';
//                 kreplace++;
//                 k++;
//             }
//         }
//         else {
//             kreplace[0] = k[0];
//             kreplace++;
//             k++;
//         }
//     }

//     return 0;
// }

static NK_Int _fastcfg_syncDefaultToTemplate(NK_JSON *pOdmObj, NK_JSON *pTemplateObj)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pOdmObj, -1);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTemplateObj, -1);

    NK_JSON *iter = NK_Nil, *item = NK_Nil;
    NK_Char kreplace[128] = {0, };
    NK_Char ktemp[128+32] = {0, };
    NK_Char kformat[128] = {0, };
    NK_Char vtemp[128] = {0, };
    NK_PChar k = NK_Nil;
    NK_PChar v = NK_Nil;

    iter = NK_JSON_GetChild(NK_JSON_GetItemOnPath(pOdmObj, "$.default"));
    if(NK_Nil == iter)
    {
        iter = NK_JSON_GetChild(NK_JSON_GetItemOnPath(pOdmObj, "$.Default"));
    }
    while (iter) {
        k = NK_JSON_KeyOf(iter);

        memset(kreplace, 0, sizeof(kreplace));
        _fastcfg_replace_json_path(k, kreplace);
        if (0 >= strnlen(kreplace, sizeof(kreplace))) {
            iter = NK_JSON_NextItem(iter);
            continue;
        }

        snprintf(ktemp, sizeof(ktemp), "$.%s", kreplace);
        item = NK_JSON_GetItemOnPath(pTemplateObj, ktemp);
        if(NK_Nil == item)
        {
            NK_LogV2()->error("can't find '%s' item in template!", ktemp);
            iter = NK_JSON_NextItem(iter);
            continue;
        }
		v = NK_JSON_Stringify(iter, NK_FALSE);
		if (NK_JS_OBJ_TYPE_STRING == NK_JSON_TypeOf(iter))
		{
			NK_JSON_SetStringOnPath(pTemplateObj, ktemp, v);
		}
		else
		{
			NK_JSON *json_value = NK_JSON_Parse(NK_JSON_Allocator(pTemplateObj),v);
			if(json_value)
			{
				if(!NK_JSON_ApplyPath(pTemplateObj, ktemp,json_value))
				{
					NK_LogV2()->error("ApplyPath '%s' to template fail!", ktemp);
				}
			}
		}
        NK_LogV2()->info("Sync: k(%s), v(%s)", ktemp, v);

        iter = NK_JSON_NextItem(iter);
    }

    return 0;
}

/*
 * CRC32 
 */
static unsigned int _s_crc32_checksum(unsigned int val , unsigned char *bytes, unsigned int len)
{
    /// CRC 
    static unsigned int CRC32_TABLE[256];
    int i = 0, ii = 0;
    unsigned int crc32 = 0;

    if (!CRC32_TABLE[1])
    {
        for(i = 0;i < 256;i++)
        {
            crc32 = i;
            for(ii = 0; ii < 8; ++ii)
            {
                crc32 = (crc32 & 1) ? (crc32 >> 1) ^ 0xEDB88320 : (crc32 >> 1);
            }
            CRC32_TABLE[i] = crc32;
        }

        return _s_crc32_checksum(val, bytes, len);
    }

    for(i = 0; i < (int)len; ++i)
    {
         val = CRC32_TABLE[((val & 0xFF) ^ bytes[i])] ^ (val >> 8);
    }

    val = ~val;
    return val;
}

int nk_fastcfg_parse_arc_bin(char *arc_path)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(arc_path, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_HasFile(arc_path), NK_FALSE);

    NK_PChar pData = NK_Nil;
    NK_EXPECT_VERBOSE_RETURN_VAL(0 < NK_ReadFile2Buffer(arc_path, &pData), NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(pData, NK_FALSE);
    if(pData)
    {
        NK_ArcCfg_st stArc = {0};
        NK_Char md5[NK_ARC_MD5_SIZE] = {0};
        memcpy(md5, pData + NK_ARC_CFG_AWB_SIZE, NK_ARC_MD5_SIZE);
        printf("-------------------------------- FastCfgmd5(%d Bytes)\n", NK_ARC_MD5_SIZE);
        printf("  FastCfgmd5:%s\n", md5);
        memcpy(&stArc, pData + NK_ARC_CFG_AWB_SIZE + NK_ARC_MD5_SIZE, sizeof(NK_ArcCfg_st));
        NK_Config_Arc_CfgDump(&stArc);
        NK_FREE(pData);
    }
    return NK_TRUE;
}

int nk_fastcfg_make_bin(char *output_path)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(output_path, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(s_PSingleton, NK_FALSE);

    struct NK_PrivatedFastCfg *thiz = &s_Singleton;

    //1. template 
    NK_JSON *pTemplateJsonRoot = _fastcfg_load_json_file(thiz->szTemplatePath);
    NK_EXPECT_VERBOSE_JUMP(pTemplateJsonRoot, __exit);

    // 2. default_venc (SUPPORT_4MP5MP ...)
    NK_ArcCfg_st stArcCfg                       = {0};
    NK_ArcConfigVenc_un *pstArcVCfg             = &stArcCfg.VencConfig;
    stVIDEOENCODE stVencChnList[VIDEO_ENC_MAX]  = {0};
    NK_ArcStitchType_en nStitchType             = EN_ARC_STITCH_TYPE_DISABLED;
    NK_Int nViChnMax                            = ARRAY_SIZE(pstArcVCfg->cfg.stViChn);
    NK_Int nVencChnMax                          = ARRAY_SIZE(pstArcVCfg->cfg.stVenc);
    NK_Int i, j                                 = 0;
    NK_Char szJsonPath[256]                     = {0};

    NK_Config_VpssDefault(pstArcVCfg->cfg.stViChn, nViChnMax, &nStitchType);
    NK_Config_VencDefault(stVencChnList, nVencChnMax);

    for(i = 0; i < nViChnMax; i++)
    {
        for(j = 0; j < nVencChnMax; j++)
        {
            NK_JSON *json = NK_Config_Venc2Json(&stVencChnList[j]);
            NK_EXPECT_VERBOSE_CONTINUE(json);

            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", i, j);
            NK_JSON_SetItemOnPath(pTemplateJsonRoot, szJsonPath, json);
        }
    }
    pstArcVCfg->cfg.stViCommon.SensorNum    = nViChnMax;
    pstArcVCfg->cfg.stViCommon.StitchType   = nStitchType;
    pstArcVCfg->cfg.stViCommon.InterfMode   = 0;

    //NK_EXPECT_VERBOSE_JUMP(NK_Nil != NK_JSON_MergePatch(pTemplateJsonRoot, defaultCfgJsonObj), __exit);

    // 4.odm 
    //NK_JSON *pOdmJsonRoot = _fastcfg_load_json_file(thiz->szOdmPath);
    
    NK_JSON *pTemplateJsonRoot = NK_Nil;
    pTemplateJsonRoot = _fastcfg_load_json_file(thiz->szTemplatePath);
    
    NK_EXPECT_VERBOSE_JUMP(pOdmJsonRoot, __exit);

    // 5. odm obj -> / -> . -> apply patch
    NK_EXPECT_VERBOSE_JUMP(0 == _fastcfg_syncDefaultToTemplate(pOdmJsonRoot, pTemplateJsonRoot), __exit);

    // 6. json obj -> struct
    NK_Config_Arc_Json2Struct(pTemplateJsonRoot, pstArcVCfg);

    // 7. calc crc and get version
    stArcCfg.version = NK_ARC_CFG_VERSION;
    NK_PByte pPos = (NK_PByte)&stArcCfg;
    stArcCfg.u32Crc = _s_crc32_checksum(0xFFFFFFFF, pPos + sizeof(stArcCfg.u32Crc), sizeof(NK_ArcCfg_st) - sizeof(unsigned int));
    NK_Config_Arc_CfgDump(&stArcCfg);
    NK_Char md5[64] = {0};
    NK_MD5_HASH_BUF(pPos, sizeof(NK_ArcCfg_st), NK_True, md5);
    NK_EXPECT_VERBOSE_JUMP(strnlen(md5, sizeof(md5)) > 0, __exit);
    NK_EXPECT_VERBOSE_JUMP(sizeof(NK_ArcCfg_st) <= NK_ARC_CFG_FAST_SIZE, __exit);

    // 7.save2flash
    if (NK_TRUE == NK_HasFile(output_path))
    {
        NK_EXPECT_VERBOSE_JUMP(0 == unlink(output_path), __exit);
        remove(output_path);
    }

    NK_Char *mem = malloc(NK_ARC_CFG_SIZE);
    NK_Char *pOffset = mem;
    memset(pOffset, 0xff, NK_ARC_CFG_SIZE);
    pOffset += NK_ARC_CFG_AWB_SIZE;
    memcpy(pOffset, md5, NK_ARC_MD5_SIZE);
    pOffset += NK_ARC_MD5_SIZE;
    memcpy(pOffset, pPos, sizeof(NK_ArcCfg_st));

    NK_LogV2()->debug("-------------------- FastCfg:");
    NK_LogV2()->debug("md5:%s, crc:%#x, Size:%u", md5, stArcCfg.u32Crc, sizeof(NK_ArcCfg_st));

    //FIXME. 48K,AKfast cfg32K,
    NK_EXPECT_VERBOSE_JUMP(0 == NK_SaveBuffer2File(output_path, mem, NK_ARC_CFG_FAST_SIZE), __exit);
    if(mem)
    {
        free(mem);
        mem = NK_Nil;
    }

    return NK_TRUE;

__exit:
    if (NK_Nil != pTemplateJsonRoot)
    {
        NK_JSON_Free(&pTemplateJsonRoot);
    }
    // if (NK_Nil != defaultCfgJsonObj)
    // {
    //     NK_JSON_Free(&defaultCfgJsonObj);
    // }
    if (NK_Nil != pOdmJsonRoot)
    {
        NK_JSON_Free(&pOdmJsonRoot);
    }
    return NK_FALSE;
}

int nk_fastcfg_init(char *template_path, char *odm_path, char *arc_path)
{
    if(!s_PSingleton)
    {
        if(template_path)
        {
            strncpy(s_Singleton.szTemplatePath, template_path, sizeof(s_Singleton.szTemplatePath) - 1);
        }
        if(odm_path)
        {
            strncpy(s_Singleton.szOdmPath, odm_path, sizeof(s_Singleton.szOdmPath) - 1);
        }
        s_PSingleton = &s_Singleton;
    }
    return NK_TRUE;
}
