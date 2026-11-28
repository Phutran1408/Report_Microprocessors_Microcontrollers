/**
  ******************************************************************************
  * @file           : Inc/fsm_automatic.h
  * @brief          : Header for Automatic Traffic Light FSM (Step 6 - Auto Mode)
  *
  * Automatic Mode provides a timed 4-phase traffic light cycle:
  *   Phase 1 (AUTO_RED1_GREEN2)   : Road 1 RED,   Road 2 GREEN  (g_time_green s)
  *   Phase 2 (AUTO_RED1_AMBER2)   : Road 1 RED,   Road 2 AMBER  (g_time_amber s)
  *   Phase 3 (AUTO_GREEN1_RED2)   : Road 1 GREEN, Road 2 RED    (g_time_green s)
  *   Phase 4 (AUTO_AMBER1_RED2)   : Road 1 AMBER, Road 2 RED    (g_time_amber s)
  *
  * Mode Transitions (via BTN_1 / BTN_USER):
  *   AUTO -> MANUAL : BTN_1 (Board 1 Left) or Nucleo B1 short press
  *
  * Safety Rules enforced:
  *   - Both roads are NEVER simultaneously GREEN
  *   - Smooth re-entry: if returning from Manual where Road 1 was GREEN,
  *     resumes at AUTO_GREEN1_RED2 to avoid abrupt color change
  *   - g_auto_reset_req flag forces cycle reload on mode return
  ******************************************************************************
  */

#ifndef __FSM_AUTOMATIC_H
#define __FSM_AUTOMATIC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "global.h"
#include "button.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "lcd.h"

/**
  * @brief  Set traffic lights and timers for the given AUTO_xxx phase.
  *         Updates g_road1_color, g_road2_color, g_road1_countdown,
  *         g_road2_countdown, TIMER_TRAFFIC_PHASE, and TIMER_COUNTDOWN_1S.
  * @param  next_status: One of AUTO_RED1_GREEN2, AUTO_RED1_AMBER2,
  *                      AUTO_GREEN1_RED2, AUTO_AMBER1_RED2
  */
void auto_enter_phase(int next_status);

/**
  * @brief  Start or resume the Automatic cycle from the most appropriate phase.
  *         If Road 1 was already GREEN (smooth re-entry from Manual),
  *         starts at AUTO_GREEN1_RED2; otherwise starts at AUTO_RED1_GREEN2.
  */
void auto_mode_reset_cycle(void);

/**
  * @brief  Periodic Automatic Mode FSM runner (called every 20ms by Scheduler).
  *         Handles:
  *           - Mode-switch request (BTN_1 / BTN_USER -> MANUAL)
  *           - AUTO_INIT / g_auto_reset_req -> calls auto_mode_reset_cycle()
  *           - 1-second countdown decrement (TIMER_COUNTDOWN_1S)
  *           - 4-phase cycle transitions (TIMER_TRAFFIC_PHASE)
  *         No-ops when status is outside the AUTO_INIT..AUTO_AMBER1_RED2 range.
  */
void fsm_automatic_run(void);

#ifdef __cplusplus
}
#endif

#endif /* __FSM_AUTOMATIC_H */
