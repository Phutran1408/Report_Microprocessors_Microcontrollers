/**
  ******************************************************************************
  * @file           : Src/software_timer.c
  * @brief          : Software timer service implementation
  ******************************************************************************
  */

#include "software_timer.h"

static int timer_counter[MAX_SOFTWARE_TIMERS] = {0};
int timer_flag[MAX_SOFTWARE_TIMERS] = {0};

void setTimer(int index, int duration_ms)
{
    if (index < 0 || index >= MAX_SOFTWARE_TIMERS) return;

    /* 10ms per tick */
    timer_counter[index] = duration_ms / 10;
    timer_flag[index] = 0;
}

void timerRun(void)
{
    for (int i = 0; i < MAX_SOFTWARE_TIMERS; i++)
    {
        if (timer_counter[i] > 0)
        {
            timer_counter[i]--;
            if (timer_counter[i] == 0)
            {
                timer_flag[i] = 1;
            }
        }
    }
}
