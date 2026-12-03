/**
  ******************************************************************************
  * @file           : Inc/fsm_tuning.h
  * @brief          : Header for Timing Adjustment FSM (Step 6 - Ngan's Task)
  *                   Adjusts Red / Green / Amber durations on LCD via buttons
  *                   and enforces traffic safety constraints:
  *                     1) T_Red = T_Green + T_Amber
  *                     2) T_Red >= 5s, T_Green >= 3s, T_Amber >= 2s
  *                     3) Never allows both roads to display GREEN simultaneously
  ******************************************************************************
  */

#ifndef __FSM_TUNING_H
#define __FSM_TUNING_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum {
    TUNING_IDLE = 0,
    TUNING_EDIT_RED,
    TUNING_EDIT_GREEN,
    TUNING_EDIT_AMBER,
    TUNING_MSG_ERROR,
    TUNING_MSG_SAVED
} TuningState_t;

typedef enum {
    TUNING_VALID_OK = 0,
    TUNING_ERR_SUM_MISMATCH,    /* Violates T_Red == T_Green + T_Amber */
    TUNING_ERR_MIN_BOUND,       /* Violates T_Red >= 5, T_Green >= 3, T_Amber >= 2 */
    TUNING_ERR_MAX_BOUND        /* Exceeds 99s display/timer limit */
} TuningValidationResult_t;

/**
  * @brief  Initialize FSM Tuning internal state.
  */
void fsm_tuning_init(void);

/**
  * @brief  Safely enter Tuning Mode from Auto/Manual Mode:
  *         - Copies current valid timings into draft buffer
  *         - Switches both roads to safe caution flashing AMBER (never both GREEN)
  *         - Renders Tuning menu on 16x2 I2C LCD
  */
void fsm_tuning_enter(void);

/**
  * @brief  Abort Tuning Mode without saving changes and restore Auto Mode.
  */
void fsm_tuning_cancel(void);

/**
  * @brief  Validate proposed Red, Green, Amber durations against all constraints.
  * @return TUNING_VALID_OK if valid, or specific error code
  */
TuningValidationResult_t fsm_tuning_validate(uint8_t red, uint8_t green, uint8_t amber);

/**
  * @brief  Periodic FSM Tuning runner (called every 10ms-20ms in Scheduler).
  *         Strictly layered: uses only button, software_timer, traffic_light, and lcd APIs.
  */
void fsm_tuning_run(void);

/**
  * @brief  Query current sub-state of FSM Tuning.
  */
TuningState_t fsm_tuning_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* __FSM_TUNING_H */
