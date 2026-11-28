/**
  ******************************************************************************
  * @file           : Src/fsm_manual.c
  * @brief          : Manual Mode FSM & Safe Mode-Switching Logic (Step 6 - Duyen)
  *
  * Button Controls in Manual Mode (2 Dual-Button Boards):
  *   - Board 1 (D7-D8):
  *       BTN_1 (Left)  : Switch to Tuning Mode (TUNING_INIT)
  *       BTN_2 (Right) : Exit Manual -> Return safely to Auto Mode (AUTO_INIT)
  *   - Board 2 (D9-D10):
  *       BTN_3 (Left)  : Request Road 1 GREEN - Road 2 RED (via 2s Amber buffer)
  *       BTN_4 (Right) : Request Road 2 GREEN - Road 1 RED (via 2s Amber buffer)
  ******************************************************************************
  */

#include "fsm_manual.h"
#include <stdio.h>

// Safe amber buffer duration (2000ms = 2s) before switching opposite road to green
#define SAFE_AMBER_DURATION 2000U

static int prev_man_status = -1;

static void fsm_manual_update_lcd(const char *row0, const char *row1)
{
    if (lcd_is_connected())
    {
        lcd_print_line(0U, row0);
        lcd_print_line(1U, row1);
    }
}

void fsm_manual_run(void) {
    if (status < MAN_INIT || status > MAN_RED1_AMBER2) {
        prev_man_status = -1;
        return;
    }

    g_system_mode = MODE_MANUAL;

    switch (status) {
        // 1. SAFE BUFFER STATE ON TRANSITION FROM AUTO TO MANUAL
        case MAN_INIT:
            button_clear_flags();
            prev_man_status = MAN_INIT;

            /*
             * Smooth Safety Handoff (Section 2.3.1):
             * Never cut an active GREEN light abruptly to RED!
             * Preserve current legal phase or complete 2s AMBER buffer first.
             */
            if (g_road1_color == GREEN) {
                status = MAN_GREEN1_RED2;
            } else if (g_road2_color == GREEN) {
                status = MAN_RED1_GREEN2;
            } else if (g_road1_color == AMBER) {
                setTimer(TIMER_TRAFFIC_PHASE, SAFE_AMBER_DURATION);
                status = MAN_AMBER1_RED2;
            } else {
                setTimer(TIMER_TRAFFIC_PHASE, SAFE_AMBER_DURATION);
                status = MAN_RED1_AMBER2;
            }
            printf("[MANUAL] Entered Manual Mode safely\r\n");
            break;

        // 2. ROAD 1 GREEN - ROAD 2 RED
        case MAN_GREEN1_RED2:
            if (prev_man_status != MAN_GREEN1_RED2) {
                prev_man_status = MAN_GREEN1_RED2;
                g_road1_color = GREEN;
                g_road2_color = RED;
                traffic_set(ROAD_1, GREEN);
                traffic_set(ROAD_2, RED);
                fsm_manual_update_lcd("MANU [R1:G R2:R]", "B3:R1-G  B4:R2-G");
            }

            // BTN_4 (Board 2 Right): Request Road 2 Green -> Transition via Road 1 Amber (2s)
            if (isButtonPressed(BTN_4)) {
                button_clear_flags();
                setTimer(TIMER_TRAFFIC_PHASE, SAFE_AMBER_DURATION);
                status = MAN_AMBER1_RED2;
            }
            // BTN_1 (Board 1 Left) or Nucleo B1: Switch to Tuning Mode
            else if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER)) {
                button_clear_flags();
                status = TUNING_INIT;
            }
            // BTN_2 (Board 1 Right): Return safely to Automatic Mode
            else if (isButtonPressed(BTN_2)) {
                button_clear_flags();
                status = AUTO_INIT;
            }
            break;

        // 3. SAFE AMBER BUFFER FOR ROAD 1 (2 SECONDS) -> THEN ROAD 2 GREEN
        case MAN_AMBER1_RED2:
            if (prev_man_status != MAN_AMBER1_RED2) {
                prev_man_status = MAN_AMBER1_RED2;
                g_road1_color = AMBER;
                g_road2_color = RED;
                traffic_set(ROAD_1, AMBER);
                traffic_set(ROAD_2, RED);
                fsm_manual_update_lcd("MANU [R1:Y R2:R]", "SAFE AMBER 2s...");
            }

            if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER)) {
                button_clear_flags();
                status = TUNING_INIT;
            } else if (isButtonPressed(BTN_2)) {
                button_clear_flags();
                status = AUTO_INIT;
            } else if (timer_flag[TIMER_TRAFFIC_PHASE] == 1U) {
                button_clear_flags();
                status = MAN_RED1_GREEN2;
            }
            break;

        // 4. ROAD 1 RED - ROAD 2 GREEN
        case MAN_RED1_GREEN2:
            if (prev_man_status != MAN_RED1_GREEN2) {
                prev_man_status = MAN_RED1_GREEN2;
                g_road1_color = RED;
                g_road2_color = GREEN;
                traffic_set(ROAD_1, RED);
                traffic_set(ROAD_2, GREEN);
                fsm_manual_update_lcd("MANU [R1:R R2:G]", "B3:R1-G  B4:R2-G");
            }

            // BTN_3 (Board 2 Left): Request Road 1 Green -> Transition via Road 2 Amber (2s)
            if (isButtonPressed(BTN_3)) {
                button_clear_flags();
                setTimer(TIMER_TRAFFIC_PHASE, SAFE_AMBER_DURATION);
                status = MAN_RED1_AMBER2;
            }
            // BTN_1 (Board 1 Left) or Nucleo B1: Switch to Tuning Mode
            else if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER)) {
                button_clear_flags();
                status = TUNING_INIT;
            }
            // BTN_2 (Board 1 Right): Return safely to Automatic Mode
            else if (isButtonPressed(BTN_2)) {
                button_clear_flags();
                status = AUTO_INIT;
            }
            break;

        // 5. SAFE AMBER BUFFER FOR ROAD 2 (2 SECONDS) -> THEN ROAD 1 GREEN
        case MAN_RED1_AMBER2:
            if (prev_man_status != MAN_RED1_AMBER2) {
                prev_man_status = MAN_RED1_AMBER2;
                g_road1_color = RED;
                g_road2_color = AMBER;
                traffic_set(ROAD_1, RED);
                traffic_set(ROAD_2, AMBER);
                fsm_manual_update_lcd("MANU [R1:R R2:Y]", "SAFE AMBER 2s...");
            }

            if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER)) {
                button_clear_flags();
                status = TUNING_INIT;
            } else if (isButtonPressed(BTN_2)) {
                button_clear_flags();
                status = AUTO_INIT;
            } else if (timer_flag[TIMER_TRAFFIC_PHASE] == 1U) {
                button_clear_flags();
                status = MAN_GREEN1_RED2;
            }
            break;

        default:
            break;
    }
}
