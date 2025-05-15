#ifndef _LIB_APIS_URL_H_
#define _LIB_APIS_URL_H_

#ifdef __cplusplus
extern "C"{
#endif

extern NK_Char *NK_Url_Encode(char const *s, size_t len, size_t *new_length);
extern NK_Size NK_Url_Decode(char *str, size_t len);

#ifdef __cplusplus
}
#endif

#endif
