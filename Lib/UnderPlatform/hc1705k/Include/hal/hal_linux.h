#ifndef HAL_LINUX_H
#define HAL_LINUX_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "selib/Core_SELib_Status.h"

void hal_delay_ms(uint32_t ms);
void hal_delay_us(uint32_t us);

/** \brief Optional hal interfaces */
Cmd_Ret hal_create_mutex(void ** ppMutex, char* pName);
Cmd_Ret hal_destroy_mutex(void * pMutex);
Cmd_Ret hal_lock_mutex(void * pMutex);
Cmd_Ret hal_unlock_mutex(void * pMutex);

#endif