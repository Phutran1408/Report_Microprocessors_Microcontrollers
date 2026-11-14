/**
  ******************************************************************************
  * @file           : Src/global.c
  * @brief          : Global shared variables implementation
  ******************************************************************************
  */

#include "global.h"

/* Default durations conforming to invariant: time_red = time_green + time_amber */
int time_red   = 5; // 5 seconds
int time_green = 3; // 3 seconds
int time_amber = 2; // 2 seconds

/* State of system */
SystemState_t status = INIT;

/* Remaining seconds on countdown */
int countdown_road1 = 5;
int countdown_road2 = 3;
