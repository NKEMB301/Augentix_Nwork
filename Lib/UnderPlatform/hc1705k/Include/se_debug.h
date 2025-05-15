#ifndef _SE_DEBUG_H
#define _SE_DEBUG_H

#include "selib/Core_SELib_Status.h"

void se_trace_config(FILE* fp);

Cmd_Ret se_trace(Cmd_Ret status);
Cmd_Ret se_trace_msg(Cmd_Ret status, const char * msg);

#endif /* _SE_DEBUG_H */
