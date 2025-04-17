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
 * @file aftr_log.h
 * @brief Logging level control interface for core audio feature-lib
 */

#ifndef AFTR_LOG_H_
#define AFTR_LOG_H_

#include <syslog.h>

void AFTR_setLog(int level);

#endif /* AFTR_LOG_H_ */