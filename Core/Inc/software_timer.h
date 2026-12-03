/*
 * software_timer.h
 *
 *  Created on: Nov 14, 2026
 *      Author: Admin
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>
#define MAX_TIMER   10
#define TIMER_CYCLE 10

extern uint8_t timer_flag[MAX_TIMER];

void setTimer(uint8_t index, uint32_t duration_ms);

void timerRun(void);


#endif /* INC_SOFTWARE_TIMER_H_ */
