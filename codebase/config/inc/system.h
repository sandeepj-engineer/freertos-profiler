/** @file  System start-up and cyclic scheduling. */
#ifndef SYSTEM_H_
#define SYSTEM_H_

#include "drv_common.h"

/** @brief Initialise the board and all application modules. */
Drv_Status_t System_Init(void);

/** @brief Run every module's main function once. Never blocks. */
void System_MainFunction(void);

#endif /* SYSTEM_H_ */
