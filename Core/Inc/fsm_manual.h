/**
  ******************************************************************************
  * @file           : Inc/fsm_manual.h
  * @brief          : Header for Single-Button Step Manual Traffic FSM (Duyen)
  ******************************************************************************
  */

#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

#include "global.h"
#include "button.h"
#include "traffic_light.h"

/**
  * @brief  Periodic Manual Mode FSM runner (called every 20ms in Scheduler).
  *         Each press of BTN_3 advances the two traffic lights by one step in
  *         the safe 4-phase ring without automatic timeout:
  *         [R1:R, R2:G] -> [R1:R, R2:Y] -> [R1:G, R2:R] -> [R1:Y, R2:R] -> ...
  */
void fsm_manual_run(void);

#endif /* INC_FSM_MANUAL_H_ */
