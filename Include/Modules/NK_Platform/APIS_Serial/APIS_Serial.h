
#ifndef NK_PLATFORM_APIS_SERIAL_H_
#define NK_PLATFORM_APIS_SERIAL_H_

NK_Int APIS_SERIAL_Init(NK_PVoid lParam);
NK_Int APIS_SERIAL_Exit(NK_PVoid lParam);
NK_Int APIS_SERIAL_SetParam(NK_Int nNumber, NK_PVoid lParam);
NK_Int APIS_SERIAL_Read(NK_Int nNumber , NK_PVoid pBuffer, NK_Int* pLen);
NK_Int APIS_SERIAL_Write(NK_Int nNumber, NK_PVoid pBuffer, NK_Int nLen);

#endif
