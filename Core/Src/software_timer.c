/*
 * software_timer.c
 *
 *  Created on: Nov 14, 2026
 *      Author: Admin
 */

#include "software_timer.h"

static uint32_t timer_counter[MAX_TIMER] = {0};
uint8_t timer_flag[MAX_TIMER] = {0};

void setTimer(uint8_t index, uint32_t duration_ms) {
    if (index >= MAX_TIMER) return;

    timer_counter[index] = duration_ms / TIMER_CYCLE;
    timer_flag[index] = 0;

    /* Raise flag immediately if requested duration is less than one tick */
    if (timer_counter[index] == 0) {
        timer_flag[index] = 1;
    }
}

void timerRun(void) {
    for (uint8_t i = 0; i < MAX_TIMER; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;
            if (timer_counter[i] == 0) {
                timer_flag[i] = 1;
            }
        }
    }
}
