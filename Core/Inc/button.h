/**
  ******************************************************************************
  * @file           : Inc/button.h
  * @brief          : Header for Multi-Stage Button Debouncing & Long-Press Driver
  ******************************************************************************
  */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include <stdint.h>

/* Total buttons: 4 external buttons (D7-D10) + 1 onboard USER button (PC13) */
#define NUM_BUTTONS             5

/* Default active-low logic definitions (button_init auto-calibrates resting state at boot) */
#define BUTTON_PRESSED_STATE    GPIO_PIN_RESET
#define BUTTON_RELEASED_STATE   GPIO_PIN_SET

/* Timing thresholds measured in 10ms scan ticks */
#define LONG_PRESS_TIME         100     /* 100 * 10ms = 1000ms (1 second hold) */
#define REPEAT_PRESS_TIME       20      /* 20  * 10ms = 200ms  (auto-repeat interval) */

/* Button identifiers mapped to the 2 Dual-Button Modules (Board 1: D7-D8 | Board 2: D9-D10) */
typedef enum {
    BTN_1 = 0,      /* D7  (Board 1 Left) : Cycle Mode (Auto->Manual->Tuning) / Select Parameter */
    BTN_2 = 1,      /* D8  (Board 1 Right): Confirm & Save (Tuning) / Return to Auto (Manual)    */
    BTN_3 = 2,      /* D9  (Board 2 Left) : Decrease (-1s) in Tuning / Step Light State (Manual) */
    BTN_4 = 3,      /* D10 (Board 2 Right): Increase (+1s) in Tuning                             */
    BTN_USER = 4    /* PC13 (Nucleo B1)   : Quick Mode Switch / Cancel Tuning                    */
} ButtonIndex_t;

/* Public API for upper-layer FSM modules */
void button_init(void);
void button_reading(void); /* Scheduled periodically every 10ms on O(1) Scheduler */
uint8_t isButtonPressed(uint8_t index);
uint8_t isButtonLongPressed(uint8_t index);
void button_clear_flags(void);

#endif /* INC_BUTTON_H_ */
