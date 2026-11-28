/**
  ******************************************************************************
  * @file           : Src/button.c
  * @brief          : 3-Sample Button Debouncing and Auto-Repeat Long-Press Driver
  ******************************************************************************
  */

#include "button.h"

/* GPIO Port & Pin lookup tables for the 5 system buttons (labels configured in .ioc) */
static GPIO_TypeDef* button_ports[NUM_BUTTONS] = {
    BTN_1_GPIO_Port,
    BTN_2_GPIO_Port,
    BTN_3_GPIO_Port,
    BTN_4_GPIO_Port,
    B1_GPIO_Port
};

static uint16_t button_pins[NUM_BUTTONS] = {
    BTN_1_Pin,
    BTN_2_Pin,
    BTN_3_Pin,
    BTN_4_Pin,
    B1_Pin
};

/* 3-stage shift registers for contact-bounce filtering (30ms stability window) */
static uint8_t KeyReg0[NUM_BUTTONS];
static uint8_t KeyReg1[NUM_BUTTONS];
static uint8_t KeyReg2[NUM_BUTTONS];

/* Previous stable state register for edge detection */
static uint8_t KeyReg3[NUM_BUTTONS];

/* Captured idle pin level at startup (automatically adapts to Active-LOW and Active-HIGH buttons) */
static uint8_t button_idle_state[NUM_BUTTONS];

/* Hold duration counters and one-shot event flags */
static uint16_t press_timer[NUM_BUTTONS];
static uint8_t flag_pressed[NUM_BUTTONS];
static uint8_t flag_long_pressed[NUM_BUTTONS];

/**
 * @brief Initialize button filter registers and capture resting logic levels.
 */
void button_init(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        uint8_t idle = (uint8_t)HAL_GPIO_ReadPin(button_ports[i], button_pins[i]);
        button_idle_state[i] = idle;

        KeyReg0[i] = idle;
        KeyReg1[i] = idle;
        KeyReg2[i] = idle;
        KeyReg3[i] = idle;

        press_timer[i] = 0;
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
    }
}

/**
 * @brief Periodic 10ms button scanning and debouncing task for O(1) Scheduler.
 */
void button_reading(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        /* Shift samples through the 3-stage debounce pipeline */
        KeyReg0[i] = KeyReg1[i];
        KeyReg1[i] = KeyReg2[i];
        KeyReg2[i] = (uint8_t)HAL_GPIO_ReadPin(button_ports[i], button_pins[i]);

        /* Accept state only when 3 consecutive 10ms samples match */
        if ((KeyReg0[i] == KeyReg1[i]) && (KeyReg1[i] == KeyReg2[i])) {
            uint8_t is_active = (KeyReg2[i] != button_idle_state[i]) ? 1U : 0U;

            /* Case 1: Stable state just transitioned */
            if (KeyReg3[i] != KeyReg2[i]) {
                KeyReg3[i] = KeyReg2[i];

                if (is_active) {
                    /* Press edge detected: raise short-press flag and arm 1s hold timer */
                    flag_pressed[i] = 1;
                    press_timer[i] = LONG_PRESS_TIME;
                } else {
                    /* Release edge detected: clear long-press flag */
                    flag_long_pressed[i] = 0;
                }
            }
            /* Case 2: Button state remains steady */
            else {
                if (is_active) {
                    if (press_timer[i] > 0) {
                        press_timer[i]--;
                        if (press_timer[i] == 0) {
                            /* Held continuously for 1s: trigger long-press and reload 200ms auto-repeat */
                            flag_long_pressed[i] = 1;
                            press_timer[i] = REPEAT_PRESS_TIME;
                        }
                    }
                }
            }
        }
    }
}

/**
 * @brief Check and consume single-press event flag for a button.
 * @param index Button index (BTN_1 .. BTN_USER)
 * @return 1 if pressed, 0 otherwise
 */
uint8_t isButtonPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_pressed[index] == 1) {
        flag_pressed[index] = 0; /* Clear immediately to prevent duplicate handling */
        return 1;
    }
    return 0;
}

/**
 * @brief Check and consume long-press / auto-repeat event flag for a button.
 * @param index Button index (BTN_1 .. BTN_USER)
 * @return 1 if long-press triggered, 0 otherwise
 */
uint8_t isButtonLongPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_long_pressed[index] == 1) {
        flag_long_pressed[index] = 0;
        return 1;
    }
    return 0;
}

/**
 * @brief Clear all pending button event flags (used during FSM mode transitions).
 */
void button_clear_flags(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
    }
}
