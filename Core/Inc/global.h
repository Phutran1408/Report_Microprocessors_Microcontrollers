/**
  ******************************************************************************
  * @file           : Inc/global.h
  * @brief          : Shared system states (Auto / Manual / Tuning), validated
  *                   timing parameters, and software timer channel definitions.
  ******************************************************************************
  */

#ifndef __GLOBAL_H
#define __GLOBAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "traffic_light.h"
#include "i2c_scan.h"

/* Default validated traffic light durations (seconds): Red (5) = Green (3) + Amber (2) */
#define TIME_DEFAULT_RED       5U
#define TIME_DEFAULT_GREEN     3U
#define TIME_DEFAULT_AMBER     2U

/* Timing safety bounds (Section 4.2.D) */
#define TIME_MIN_RED           5U
#define TIME_MIN_GREEN         3U
#define TIME_MIN_AMBER         2U
#define TIME_MAX_PHASE         99U

/* Dedicated Software Timer channels (software_timer.h MAX_TIMER = 10) */
#define TIMER_TRAFFIC_PHASE    0U   /* Phase duration timer in Auto & Manual */
#define TIMER_LED_HEARTBEAT    1U   /* 500ms onboard LD2 (PA5) blink */
#define TIMER_COUNTDOWN_1S     2U   /* 1000ms countdown tick for LCD Row 0 */
#define TIMER_TUNING_BLINK     3U   /* 500ms caution AMBER blink in Tuning mode */
#define TIMER_TUNING_MSG       4U   /* Non-blocking LCD feedback message timer */

/* Unified FSM status codes across Automatic, Manual, and Tuning modes */
#define AUTO_INIT              1
#define AUTO_RED1_GREEN2       2
#define AUTO_RED1_AMBER2       3
#define AUTO_GREEN1_RED2       4
#define AUTO_AMBER1_RED2       5

#define MAN_INIT               20
#define MAN_GREEN1_RED2        21
#define MAN_AMBER1_RED2        22
#define MAN_RED1_GREEN2        23
#define MAN_RED1_AMBER2        24

#define TUNING_INIT            30
#define TUNING_MODE_ACTIVE     31

/* Top-level operating mode enum */
typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
} SystemMode_t;

/* Global unified FSM state variable (shared with fsm_automatic, fsm_manual, fsm_tuning) */
extern int status;

/* Current high-level system mode */
extern SystemMode_t g_system_mode;

/* Active validated phase durations (in seconds), guaranteed g_time_red == g_time_green + g_time_amber */
extern uint8_t g_time_red;
extern uint8_t g_time_green;
extern uint8_t g_time_amber;

/* Live intersection state for smart LCD Row 0 display & smooth mode handoff */
extern uint8_t g_road1_color;
extern uint8_t g_road2_color;
extern uint8_t g_road1_countdown;
extern uint8_t g_road2_countdown;

/* Set to 1 when returning to MODE_AUTO so Auto FSM reloads timers cleanly */
extern uint8_t g_auto_reset_req;

/* Global telemetry variables exposed directly for STM32CubeIDE Live Expressions */
extern volatile float temperature;
extern volatile float humidity;
extern I2C_ScanResult_t g_i2c_scan;

/**
  * @brief  Initialize global state variables to safe validated defaults.
  */
void global_init(void);

/**
  * @brief  Periodic smart LCD updater for Row 0 (Mode + Countdown) and
  *         Row 1 (DHT20 Temperature & Humidity) in Automatic mode.
  */
void lcd_display_update_task(void);

#ifdef __cplusplus
}
#endif

#endif /* __GLOBAL_H */
