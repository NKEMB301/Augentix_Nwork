


#ifndef _LIB_APIS_BASE64_H_
#define _LIB_APIS_BASE64_H_

#ifdef __cplusplus
extern "C"{
#endif

NK_SSize NK_Base64_EncodeV2(NK_PVoid origin, NK_Size len, NK_PChar stack, NK_Size stacklen);
NK_SSize NK_Base64_DecodeV2(NK_PChar base64, NK_PVoid stack, NK_Size stacklen);

#ifdef __cplusplus
}
#endif

#endif



