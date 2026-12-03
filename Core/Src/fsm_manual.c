/**
  ******************************************************************************
  * @file           : Src/fsm_manual.c
  * @brief          : Manual Mode FSM - Single-Button Step Control (Step 6 - Duyen)
  *
  * Operation in Manual Mode:
  *   - All states (including Yellow/Amber) hold indefinitely until a button is pressed.
  *   - BTN_3 (Board 2 Left) steps through the safe 4-state traffic cycle:
  *       [R1:R, R2:G] -> [R1:R, R2:Y] -> [R1:G, R2:R] -> [R1:Y, R2:R] -> repeat
  *   - BTN_1 (Board 1 Left) / Nucleo B1 : Switch to Tuning Mode (TUNING_INIT)
  *   - BTN_2 (Board 1 Right)            : Return smoothly to Automatic Mode (AUTO_INIT)
  *   - LCD Row 0 displays "MANU [R1:x R2:y]"; Row 1 continues showing DHT20 Temp & Humidity.
  ******************************************************************************
  */

#include "fsm_manual.h"
#include <stdio.h>

static int prev_man_status = -1;

static void fsm_manual_apply_lights(uint8_t r1_color, uint8_t r2_color)
{
    g_road1_color = r1_color;
    g_road2_color = r2_color;
    traffic_set(ROAD_1, r1_color);
    traffic_set(ROAD_2, r2_color);
    /* Refresh LCD Row 0 immediately while preserving DHT20 data on Row 1 */
    lcd_display_update_task();
}

static void fsm_manual_check_mode_buttons(void)
{
    if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER))
    {
        button_clear_flags();
        status = TUNING_INIT;
    }
    else if (isButtonPressed(BTN_2))
    {
        button_clear_flags();
        status = AUTO_INIT;
    }
}

void fsm_manual_run(void)
{
    if (status < MAN_INIT || status > MAN_AMBER1_RED2)
    {
        prev_man_status = -1;
        return;
    }

    g_system_mode = MODE_MANUAL;

    switch (status)
    {
        /* Inherit current phase smoothly when entering Manual Mode (defaults to R1:R, R2:G) */
        case MAN_INIT:
            button_clear_flags();
            prev_man_status = MAN_INIT;

            if (g_road1_color == RED && g_road2_color == AMBER)
            {
                status = MAN_RED1_AMBER2;
            }
            else if (g_road1_color == GREEN && g_road2_color == RED)
            {
                status = MAN_GREEN1_RED2;
            }
            else if (g_road1_color == AMBER && g_road2_color == RED)
            {
                status = MAN_AMBER1_RED2;
            }
            else
            {
                status = MAN_RED1_GREEN2;
            }
            printf("[MANUAL] Entered Manual Mode\r\n");
            break;

        /* State 1: R1 = RED, R2 = GREEN  --(BTN_3)-->  R1 = RED, R2 = AMBER */
        case MAN_RED1_GREEN2:
            if (prev_man_status != MAN_RED1_GREEN2)
            {
                prev_man_status = MAN_RED1_GREEN2;
                fsm_manual_apply_lights(RED, GREEN);
            }

            if (isButtonPressed(BTN_3))
            {
                status = MAN_RED1_AMBER2;
            }
            else
            {
                fsm_manual_check_mode_buttons();
            }
            break;

        /* State 2: R1 = RED, R2 = AMBER  --(BTN_3)-->  R1 = GREEN, R2 = RED */
        case MAN_RED1_AMBER2:
            if (prev_man_status != MAN_RED1_AMBER2)
            {
                prev_man_status = MAN_RED1_AMBER2;
                fsm_manual_apply_lights(RED, AMBER);
            }

            if (isButtonPressed(BTN_3))
            {
                status = MAN_GREEN1_RED2;
            }
            else
            {
                fsm_manual_check_mode_buttons();
            }
            break;

        /* State 3: R1 = GREEN, R2 = RED  --(BTN_3)-->  R1 = AMBER, R2 = RED */
        case MAN_GREEN1_RED2:
            if (prev_man_status != MAN_GREEN1_RED2)
            {
                prev_man_status = MAN_GREEN1_RED2;
                fsm_manual_apply_lights(GREEN, RED);
            }

            if (isButtonPressed(BTN_3))
            {
                status = MAN_AMBER1_RED2;
            }
            else
            {
                fsm_manual_check_mode_buttons();
            }
            break;

        /* State 4: R1 = AMBER, R2 = RED  --(BTN_3)-->  R1 = RED, R2 = GREEN */
        case MAN_AMBER1_RED2:
            if (prev_man_status != MAN_AMBER1_RED2)
            {
                prev_man_status = MAN_AMBER1_RED2;
                fsm_manual_apply_lights(AMBER, RED);
            }

            if (isButtonPressed(BTN_3))
            {
                status = MAN_RED1_GREEN2;
            }
            else
            {
                fsm_manual_check_mode_buttons();
            }
            break;

        default:
            status = MAN_RED1_GREEN2;
            break;
    }
}
