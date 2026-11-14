/**
  ******************************************************************************
  * @file           : Inc/global.h
  * @brief          : Global definitions and state machine types for BTL CO3009
  ******************************************************************************
  */

#ifndef __GLOBAL_H
#define __GLOBAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "traffic_light.h"
#include "software_timer.h"

/* State Definitions according to BTL Guide (Section 6.1) */
typedef enum {
    INIT = 0,
    AUTO_RED1_GREEN2,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2,
    MAN_INIT,
    MAN_RED1_GREEN2,
    MAN_RED1_AMBER2,
    MAN_GREEN1_RED2,
    MAN_AMBER1_RED2,
    TUNING_INIT
} SystemState_t;

/* Traffic Light Durations in seconds (time_red = time_green + time_amber) */
extern int time_red;
extern int time_green;
extern int time_amber;

/* Current System State */
extern SystemState_t status;

/* Remaining countdown times (in seconds) for Road 1 and Road 2 */
extern int countdown_road1;
extern int countdown_road2;

#ifdef __cplusplus
}
#endif

#endif /* __GLOBAL_H */
