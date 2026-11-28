/**
  ******************************************************************************
  * @file           : Src/fsm_tuning.c
  * @brief          : Implementation of Timing Adjustment FSM (Step 6 - Ngan)
  *                   Hardware-independent FSM (zero HAL_GPIO_* / HAL_Delay calls).
  *
  * Button Controls in MODE_TUNING (2 Dual-Button Boards):
  *   - Board 1 (D7-D8):
  *       BTN_1 (Short) : Cycle parameter [RED -> GREEN -> AMBER -> RED]
  *       BTN_1 (Long)  : Cancel & return to MODE_AUTO keeping old cycle values
  *       BTN_2 (Short) : Validate & Save (if invalid -> 'ERR: R != G + Y', keep old)
  *   - Board 2 (D9-D10):
  *       BTN_3 (Short/Hold) : Decrease selected parameter (-1s, auto-repeat 200ms)
  *       BTN_4 (Short/Hold) : Increase selected parameter (+1s, auto-repeat 200ms)
  *   - Nucleo B1 (BTN_USER) : Cancel & return to MODE_AUTO keeping old cycle values
  ******************************************************************************
  */

#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "software_timer.h"
#include "traffic_light.h"
#include "lcd.h"
#include <stdio.h>

#define TUNING_BLINK_MS       250U
#define TUNING_ERR_DISPLAY_MS 2000U
#define TUNING_OK_DISPLAY_MS  1000U

static TuningState_t tuning_state = TUNING_IDLE;
static uint8_t draft_red   = TIME_DEFAULT_RED;
static uint8_t draft_green = TIME_DEFAULT_GREEN;
static uint8_t draft_amber = TIME_DEFAULT_AMBER;
static uint8_t blink_phase = 1U;
static uint8_t lcd_needs_refresh = 0U;
static TuningValidationResult_t last_val_error = TUNING_VALID_OK;

static void fsm_tuning_apply_blink(void)
{
    switch (tuning_state)
    {
        case TUNING_EDIT_RED:
        case TUNING_MSG_ERROR:
            g_road1_color = blink_phase ? RED : OFF;
            g_road2_color = blink_phase ? RED : OFF;
            break;

        case TUNING_EDIT_GREEN:
            /*
             * Blink GREEN on both modules in alternating phase (R1 ON / R2 OFF <-> R1 OFF / R2 ON)
             * so both modules visibly blink GREEN while strictly preserving the safety law:
             * Road 1 and Road 2 are NEVER simultaneously GREEN at any instant.
             */
            g_road1_color = blink_phase ? GREEN : OFF;
            g_road2_color = blink_phase ? OFF   : GREEN;
            break;

        case TUNING_EDIT_AMBER:
        case TUNING_MSG_SAVED:
        default:
            g_road1_color = blink_phase ? AMBER : OFF;
            g_road2_color = blink_phase ? AMBER : OFF;
            break;
    }

    traffic_set(ROAD_1, g_road1_color);
    traffic_set(ROAD_2, g_road2_color);
}

static void fsm_tuning_restart_blink(void)
{
    blink_phase = 1U;
    fsm_tuning_apply_blink();
    setTimer(TIMER_TUNING_BLINK, TUNING_BLINK_MS);
}

static void fsm_tuning_exit_to_auto(void)
{
    tuning_state = TUNING_IDLE;
    g_road1_color = AMBER;
    g_road2_color = AMBER;
    g_system_mode = MODE_AUTO;
    g_auto_reset_req = 1U;
    status = AUTO_INIT;
    button_clear_flags();
}

static void fsm_tuning_render_lcd(void)
{
    if (!lcd_is_connected())
    {
        return;
    }

    char row0[17];
    char row1[17];

    switch (tuning_state)
    {
        case TUNING_EDIT_RED:
            (void)snprintf(row0, sizeof(row0), "TUNE [RED] : %02us", (unsigned int)draft_red);
            (void)snprintf(row1, sizeof(row1), "R:%02u G:%02u Y:%02u  ",
                           (unsigned int)draft_red,
                           (unsigned int)draft_green,
                           (unsigned int)draft_amber);
            break;

        case TUNING_EDIT_GREEN:
            (void)snprintf(row0, sizeof(row0), "TUNE [GRN] : %02us", (unsigned int)draft_green);
            (void)snprintf(row1, sizeof(row1), "R:%02u G:%02u Y:%02u  ",
                           (unsigned int)draft_red,
                           (unsigned int)draft_green,
                           (unsigned int)draft_amber);
            break;

        case TUNING_EDIT_AMBER:
            (void)snprintf(row0, sizeof(row0), "TUNE [AMB] : %02us", (unsigned int)draft_amber);
            (void)snprintf(row1, sizeof(row1), "R:%02u G:%02u Y:%02u  ",
                           (unsigned int)draft_red,
                           (unsigned int)draft_green,
                           (unsigned int)draft_amber);
            break;

        case TUNING_MSG_ERROR:
            if (last_val_error == TUNING_ERR_MIN_BOUND)
            {
                (void)snprintf(row0, sizeof(row0), "ERR: R>=5 G3 Y2 ");
            }
            else
            {
                /* Exact message specified in BTL Guide Section 4.2.D */
                (void)snprintf(row0, sizeof(row0), "ERR: R != G + Y ");
            }
            (void)snprintf(row1, sizeof(row1), "KEEP R%02u G%02u Y%02u",
                           (unsigned int)g_time_red,
                           (unsigned int)g_time_green,
                           (unsigned int)g_time_amber);
            break;

        case TUNING_MSG_SAVED:
            (void)snprintf(row0, sizeof(row0), "SAVED! R=G+Y OK ");
            (void)snprintf(row1, sizeof(row1), "NEW  R%02u G%02u Y%02u",
                           (unsigned int)g_time_red,
                           (unsigned int)g_time_green,
                           (unsigned int)g_time_amber);
            break;

        default:
            return;
    }

    lcd_print_line(0U, row0);
    lcd_print_line(1U, row1);
}

static void adjust_value(uint8_t *val, int8_t delta)
{
    if (val == NULL)
    {
        return;
    }
    if (delta > 0)
    {
        if (*val < TIME_MAX_PHASE)
        {
            (*val)++;
        }
        else
        {
            *val = 1U;
        }
    }
    else if (delta < 0)
    {
        if (*val > 1U)
        {
            (*val)--;
        }
        else
        {
            *val = TIME_MAX_PHASE;
        }
    }
}

void fsm_tuning_init(void)
{
    tuning_state = TUNING_IDLE;
    draft_red    = g_time_red;
    draft_green  = g_time_green;
    draft_amber  = g_time_amber;
    blink_phase  = 1U;
    lcd_needs_refresh = 0U;
    last_val_error = TUNING_VALID_OK;
}

void fsm_tuning_enter(void)
{
    draft_red   = g_time_red;
    draft_green = g_time_green;
    draft_amber = g_time_amber;

    g_system_mode = MODE_TUNING;
    status        = TUNING_MODE_ACTIVE;
    tuning_state  = TUNING_EDIT_RED;
    last_val_error = TUNING_VALID_OK;

    button_clear_flags();

    /* Immediately blink RED LED (2 Hz) since TUNING_EDIT_RED is selected first */
    fsm_tuning_restart_blink();

    lcd_needs_refresh = 1U;
    printf("[TUNING] Entered Tuning Mode (Current R=%us, G=%us, Y=%us)\r\n",
           (unsigned int)g_time_red,
           (unsigned int)g_time_green,
           (unsigned int)g_time_amber);
}

void fsm_tuning_cancel(void)
{
    draft_red   = g_time_red;
    draft_green = g_time_green;
    draft_amber = g_time_amber;
    printf("[TUNING] Cancelled. Keeping R=%us, G=%us, Y=%us\r\n",
           (unsigned int)g_time_red,
           (unsigned int)g_time_green,
           (unsigned int)g_time_amber);
    fsm_tuning_exit_to_auto();
}

TuningValidationResult_t fsm_tuning_validate(uint8_t red, uint8_t green, uint8_t amber)
{
    if (red > TIME_MAX_PHASE || green > TIME_MAX_PHASE || amber > TIME_MAX_PHASE)
    {
        return TUNING_ERR_MAX_BOUND;
    }

    /* Check invariant traffic equation first so 'ERR: R != G + Y' is prioritized */
    if ((uint16_t)red != ((uint16_t)green + (uint16_t)amber))
    {
        return TUNING_ERR_SUM_MISMATCH;
    }

    /* Check minimum phase safety durations: T_Red >= 5s, T_Green >= 3s, T_Amber >= 2s */
    if (red < TIME_MIN_RED || green < TIME_MIN_GREEN || amber < TIME_MIN_AMBER)
    {
        return TUNING_ERR_MIN_BOUND;
    }

    return TUNING_VALID_OK;
}

void fsm_tuning_run(void)
{
    if (status == TUNING_INIT)
    {
        fsm_tuning_enter();
    }
    else if (status != TUNING_MODE_ACTIVE && g_system_mode != MODE_TUNING)
    {
        tuning_state = TUNING_IDLE;
        return;
    }

    if (tuning_state == TUNING_IDLE)
    {
        fsm_tuning_enter();
    }

    /* Non-blocking 2 Hz (250ms) blinking of the currently selected LED color */
    if (timer_flag[TIMER_TUNING_BLINK] == 1U)
    {
        blink_phase = (uint8_t)(!blink_phase);
        fsm_tuning_apply_blink();
        setTimer(TIMER_TUNING_BLINK, TUNING_BLINK_MS);
    }

    switch (tuning_state)
    {
        case TUNING_EDIT_RED:
        case TUNING_EDIT_GREEN:
        case TUNING_EDIT_AMBER:
        {
            /* Cancel / Exit without saving via Long-press BTN_1 or USER Button (PC13) */
            if (isButtonLongPressed(BTN_1) || isButtonPressed(BTN_USER))
            {
                fsm_tuning_cancel();
                return;
            }

            /* BTN_1 (Board 1 Left) Short-press: Switch parameter RED -> GREEN -> AMBER -> RED */
            if (isButtonPressed(BTN_1))
            {
                if (tuning_state == TUNING_EDIT_RED)
                {
                    tuning_state = TUNING_EDIT_GREEN;
                }
                else if (tuning_state == TUNING_EDIT_GREEN)
                {
                    tuning_state = TUNING_EDIT_AMBER;
                }
                else
                {
                    tuning_state = TUNING_EDIT_RED;
                }
                fsm_tuning_restart_blink();
                lcd_needs_refresh = 1U;
            }

            /* BTN_3 (Board 2 Left) Short or Long-press: Decrease -1s */
            if (isButtonPressed(BTN_3) || isButtonLongPressed(BTN_3))
            {
                if (tuning_state == TUNING_EDIT_RED)
                {
                    adjust_value(&draft_red, -1);
                }
                else if (tuning_state == TUNING_EDIT_GREEN)
                {
                    adjust_value(&draft_green, -1);
                }
                else
                {
                    adjust_value(&draft_amber, -1);
                }
                lcd_needs_refresh = 1U;
            }

            /* BTN_4 (Board 2 Right) Short or Long-press: Increase +1s */
            if (isButtonPressed(BTN_4) || isButtonLongPressed(BTN_4))
            {
                if (tuning_state == TUNING_EDIT_RED)
                {
                    adjust_value(&draft_red, +1);
                }
                else if (tuning_state == TUNING_EDIT_GREEN)
                {
                    adjust_value(&draft_green, +1);
                }
                else
                {
                    adjust_value(&draft_amber, +1);
                }
                lcd_needs_refresh = 1U;
            }

            /* BTN_2 (Board 1 Right) Short-press: Validate & Confirm Save */
            if (isButtonPressed(BTN_2))
            {
                TuningValidationResult_t res = fsm_tuning_validate(draft_red, draft_green, draft_amber);
                if (res == TUNING_VALID_OK)
                {
                    g_time_red   = draft_red;
                    g_time_green = draft_green;
                    g_time_amber = draft_amber;

                    tuning_state = TUNING_MSG_SAVED;
                    fsm_tuning_restart_blink();
                    setTimer(TIMER_TUNING_MSG, TUNING_OK_DISPLAY_MS);
                    lcd_needs_refresh = 1U;

                    printf("[TUNING] SAVED OK: R=%us, G=%us, Y=%us\r\n",
                           (unsigned int)g_time_red,
                           (unsigned int)g_time_green,
                           (unsigned int)g_time_amber);
                }
                else
                {
                    /* Reject invalid configuration, preserve old cycle values */
                    last_val_error = res;
                    tuning_state = TUNING_MSG_ERROR;
                    fsm_tuning_restart_blink();
                    setTimer(TIMER_TUNING_MSG, TUNING_ERR_DISPLAY_MS);
                    lcd_needs_refresh = 1U;

                    printf("[TUNING] ERR: Invalid (R=%u, G=%u, Y=%u). Keeping R=%u, G=%u, Y=%u\r\n",
                           (unsigned int)draft_red,
                           (unsigned int)draft_green,
                           (unsigned int)draft_amber,
                           (unsigned int)g_time_red,
                           (unsigned int)g_time_green,
                           (unsigned int)g_time_amber);
                }
            }
            break;
        }

        case TUNING_MSG_ERROR:
        {
            /* Allow user to immediately resume editing if they press BTN_1/3/4 */
            if (isButtonPressed(BTN_1) || isButtonPressed(BTN_3) || isButtonPressed(BTN_4))
            {
                tuning_state = TUNING_EDIT_RED;
                fsm_tuning_restart_blink();
                lcd_needs_refresh = 1U;
                break;
            }
            /* After 2s error notice (or BTN_2), restore old config and return safely to MODE_AUTO */
            if (timer_flag[TIMER_TUNING_MSG] == 1U || isButtonPressed(BTN_2))
            {
                draft_red   = g_time_red;
                draft_green = g_time_green;
                draft_amber = g_time_amber;
                fsm_tuning_exit_to_auto();
                return;
            }
            break;
        }

        case TUNING_MSG_SAVED:
        {
            if (timer_flag[TIMER_TUNING_MSG] == 1U || isButtonPressed(BTN_2))
            {
                fsm_tuning_exit_to_auto();
                return;
            }
            break;
        }

        default:
            tuning_state = TUNING_EDIT_RED;
            lcd_needs_refresh = 1U;
            break;
    }

    if (lcd_needs_refresh)
    {
        lcd_needs_refresh = 0U;
        fsm_tuning_render_lcd();
    }
}

TuningState_t fsm_tuning_get_state(void)
{
    return tuning_state;
}
