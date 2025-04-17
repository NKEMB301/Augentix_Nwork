
#ifndef __FIRMWARE_FLASH_H__
#define __FIRMWARE_FLASH_H__

#include "NK_Export.h"
#include <NkUtils/types.h>

typedef enum enFLASHERRORTYPE_
{
	EN_FLASH_ERROR_SUCCESS = (0),
	EN_FLASH_ERROR_FAILED,
	EN_FLASH_ERROR_MALLOC_FAILURE,

	EN_FLASH_ERROR_MTD_OPEN = (0x1001),////
	EN_FLASH_ERROR_MTD_GETINFO,////
	EN_FLASH_ERROR_MTD_NANDFLASH,////
	EN_FLASH_ERROR_MTD_TOOBIG,////
	EN_FLASH_ERROR_MTD_ERASE,////
	EN_FLASH_ERROR_MTD_WRITE,////
	EN_FLASH_ERROR_MTD_READ,////

	EN_FLASH_ERROR_UNKNOW,
}enFLASHERROR;

typedef NK_Int (*fFLASHRATE)(NK_UInt32 nTotal, NK_UInt32 nWrite);

typedef struct tagFIRMWARE_FLASH_
{
	NK_Int (*write)(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PChar pRawBuf, NK_UInt32 nBufSize,NK_Int* nError);
	NK_Int (*write_ex)(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PChar pRawBuf, NK_UInt32 nBufSize,NK_Int* nError);

	NK_Int (*AnalogWrite)(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PChar pRawBuf, NK_UInt32 nBufSize,NK_Int* nError);

	NK_Int (*read)(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PVoid* pReadBuf, NK_UInt32* pReadLen,NK_Int* nError);
	NK_Int (*read_ex)(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PVoid pReadBuf, NK_UInt32 pReadLen,NK_Int* nError);

	NK_Int (*erase)(NK_PChar pstrDevice,NK_Int* nError);

	NK_Int (*setRate)(NK_UInt32 nTotal, fFLASHRATE pRateFuch);

	NK_UInt32 (*getSize)(NK_PChar pstrDevice);

}sfFWFLASH,*psfFWFLASH;

NK_Void InstFwFlash(psfFWFLASH pSocketFuch);
psfFWFLASH GetInstFwFlash();

#endif
