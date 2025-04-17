#ifndef _APIS_PLATSYSTEM_H_
#define _APIS_PLATSYSTEM_H_

#ifdef __cplusplus
extern "C"{
#endif
NK_Int APIS_PLATSYSTEM_Init(NK_PVoid lParam);

NK_Int APIS_PLATSYSTEM_Exit();

NK_Int APIS_PLATSYSTEM_Set(NK_Int enmuType, NK_Int nValue, NK_Int Size);

NK_Int APIS_PLATSYSTEM_Get(NK_Int enmuType, NK_PVoid pValue, NK_Int Size);

#ifdef __cplusplus
}
#endif


#endif
