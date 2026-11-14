/**
  ******************************************************************************
  * @file           : Inc/software_timer.h
  * @brief          : Software timer service driven by 10ms hardware timer interrupt
  ******************************************************************************
  */

#ifndef __SOFTWARE_TIMER_H
#define __SOFTWARE_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define MAX_SOFTWARE_TIMERS  10

/* Predefined timer channels */
#define TIMER_FSM            0   /* Timer for state machine transitions */
#define TIMER_COUNTDOWN      1   /* 1-second countdown clock for traffic display */
#define TIMER_DHT20          2   /* 2-second periodic DHT20 sensor reading */
#define TIMER_HEARTBEAT      3   /* 500ms heartbeat LED toggle */

extern int timer_flag[MAX_SOFTWARE_TIMERS];

/**
  * @brief Set timer duration in milliseconds (resolution: 10ms per tick)
  * @param index: timer channel (0 to MAX_SOFTWARE_TIMERS - 1)
  * @param duration_ms: duration in milliseconds
  */
void setTimer(int index, int duration_ms);

/**
  * @brief Update software timers. Called inside 10ms timer interrupt callback.
  */
void timerRun(void);

#ifdef __cplusplus
}
#endif

#endif /* __SOFTWARE_TIMER_H */
