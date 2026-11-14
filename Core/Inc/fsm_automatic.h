/**
  ******************************************************************************
  * @file           : Inc/fsm_automatic.h
  * @brief          : Finite State Machine for Automatic Traffic Light Mode (Step 6)
  ******************************************************************************
  */

#ifndef __FSM_AUTOMATIC_H
#define __FSM_AUTOMATIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "global.h"

/**
  * @brief  Initialize Automatic Traffic Light FSM.
  */
void fsm_automatic_init(void);

/**
  * @brief  Run Automatic Traffic Light FSM transitions & countdowns.
  */
void fsm_automatic_run(void);

#ifdef __cplusplus
}
#endif

#endif /* __FSM_AUTOMATIC_H */
