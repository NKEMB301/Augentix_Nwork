/******************************************************************************
*
* Copyright (c) Augentix Inc. - All Rights Reserved
*
* Unauthorized copying of this file, via any medium is strictly prohibited.
*
* Proprietary and confidential.
*
******************************************************************************/

/**
 * @file vftr_log.h
 * @brief Logging level control interface for core video feature-lib
 */

#ifndef VFTR_LOG_H_
#define VFTR_LOG_H_

#include <syslog.h>

void VFTR_setLog(int level);

#endif /* VFTR_LOG_H_ */